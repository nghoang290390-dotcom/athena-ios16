//! Reconcile archived QEMU observations independently of the result summaries.
//! Input is local only. No extraction, networking, guest start or device access.
use athena_board::{check_window, gold_16k, MapError, Span, LAB_WINDOW, TIMER_HZ};
use serde_json::Value;
use std::{
    collections::BTreeSet,
    env, fs,
    path::{Path, PathBuf},
};

#[derive(Default, Debug, PartialEq, Eq)]
struct Traffic {
    read: u64,
    backing: u64,
    overlay_reads: u64,
    other: u64,
    writes: u64,
}
fn replay(log: &str, root: Span) -> Result<Traffic, &'static str> {
    let mut dirty = BTreeSet::new();
    let mut t = Traffic::default();
    let mut lines = log.lines();
    if lines.next() != Some("SDCC1=PIO+ADMA2(read) GPT=synthetic backing=read-only overlay=ram") {
        return Err("not a read-only lab trace");
    }
    let done = lines.next_back().ok_or("missing final summary")?;
    if !done.starts_with("done ") {
        return Err("truncated log");
    }
    for line in lines {
        let mut w = line.split_ascii_whitespace();
        if w.next() != Some("cmd") {
            return Err("unexpected record");
        }
        let mut number = || {
            w.next()
                .ok_or("missing field")?
                .parse::<u64>()
                .map_err(|_| "bad integer")
        };
        let op = number()?;
        let lba = number()?;
        let n = number()?;
        if w.next().is_some() {
            return Err("trailing fields");
        }
        if !matches!(op, 17 | 18 | 24 | 25) {
            continue;
        }
        if !(1..=65536).contains(&n) || (matches!(op, 17 | 24) && n != 1) {
            return Err("bad block count");
        }
        let end = lba.checked_add(n).ok_or("LBA overflow")?;
        for sector in lba..end {
            if matches!(op, 24 | 25) {
                if dirty.len() >= 1_048_576 {
                    return Err("fixture overlay too large");
                }
                dirty.insert(sector);
                t.writes += 1;
            } else {
                t.read += 1;
                if sector < root.start() || sector >= root.end() {
                    t.other += 1
                } else if dirty.contains(&sector) {
                    t.overlay_reads += 1
                } else {
                    t.backing += 1
                }
            }
        }
    }
    for (key, expected) in [
        ("sectors_read", t.read),
        ("root_reads", t.backing),
        ("sectors_cow", t.writes),
        ("errors", 0),
    ] {
        let mut values = done
            .split_whitespace()
            .filter_map(|s| s.split_once('='))
            .filter(|p| p.0 == key);
        if values.next().and_then(|(_, v)| v.parse::<u64>().ok()) != Some(expected)
            || values.next().is_some()
        {
            return Err("summary differs from command trace");
        }
    }
    Ok(t)
}

const HEAD: &str = "SDCC1=PIO+ADMA2(read) GPT=synthetic backing=read-only overlay=ram\n";
const END: &str = "done sectors_read=6 root_reads=3 sectors_cow=1 errors=0\n";
#[test]
fn sector_provenance_and_order() {
    let trace = format!("{HEAD}cmd 18 9 3\ncmd 24 11 1\ncmd 18 11 3\n{END}");
    let root = Span::bounds(10, 13).unwrap();
    assert_eq!(
        replay(&trace, root).unwrap(),
        Traffic {
            read: 6,
            backing: 3,
            overlay_reads: 1,
            other: 2,
            writes: 1
        }
    );
    assert!(replay(&trace.replace("root_reads=3", "root_reads=4"), root).is_err());
    assert!(replay(
        &trace.replace("root_reads=3", "root_reads=3 root_reads=3"),
        root
    )
    .is_err());
    assert!(replay(&trace.replace("overlay=ram", "overlay=none"), root).is_err());
}

#[test]
fn bad_storage_telemetry() {
    let root = Span::bounds(10, 13).unwrap();
    for bad in [
        "cmd 18 18446744073709551615 2",
        "cmd 17 4 0",
        "cmd 17 1 2",
        "cmd 18 4 65537",
        "cmd 24 x 1",
        "cmd 18 0 1 extra",
    ] {
        let input =
            format!("{HEAD}{bad}\ndone sectors_read=0 root_reads=0 sectors_cow=0 errors=0\n");
        assert!(replay(&input, root).is_err());
    }
    assert!(replay(HEAD, root).is_err());
}

fn text(p: &Path) -> String {
    fs::read_to_string(p).unwrap_or_else(|e| panic!("{}: {e}", p.display()))
}
fn json(p: &Path) -> Value {
    serde_json::from_str(&text(p)).unwrap()
}
fn rows(v: &Value) -> Vec<Span> {
    v.as_array()
        .unwrap()
        .iter()
        .map(|r| {
            assert_eq!(r.as_array().unwrap().len(), 2);
            Span::bounds(r[0].as_u64().unwrap(), r[1].as_u64().unwrap()).unwrap()
        })
        .collect()
}
fn path() -> PathBuf {
    PathBuf::from(
        env::var_os("ATHENA_FT57").expect("set ATHENA_FT57 to the extracted FT57 directory"),
    )
}

#[test]
#[ignore = "requires the private FT57 observations"]
fn compare_lab_map() {
    let b = path().join("board/inputs");
    let ram = json(&b.join("ram.json"));
    let prof = json(&b.join("profile.json"));
    let banks = rows(&ram["system"]);
    let reserved = rows(&ram["reserved"]);
    assert_eq!((banks.len(), reserved.len()), (3, 18));
    assert_eq!(prof["timer_hz"], TIMER_HZ);
    assert_eq!(prof["vm_granule"], 16384);
    assert_eq!(prof["xnu_handoff_affinity"], Value::Null);
    let reg = u64::from_str_radix(
        prof["mmfr0_gold"]
            .as_str()
            .unwrap()
            .trim_start_matches("0x"),
        16,
    )
    .unwrap();
    let cores = prof["vm_affinities"]
        .as_array()
        .unwrap()
        .iter()
        .map(|v| u32::try_from(v.as_u64().unwrap()).unwrap())
        .collect::<Vec<_>>();
    assert_eq!(cores, [0x100, 0x101, 0x102, 0x103]);
    for a in cores {
        assert!(gold_16k(a, reg))
    }
    assert_eq!(check_window(LAB_WINDOW, &banks, &reserved, &[]), Ok(()));
    let donor = Span::bounds(0xb0000000, 0x100000000).unwrap();
    assert!(
        matches!(check_window(donor,&banks,&reserved,&[]),Err(MapError::Reserved(r)) if r.start()==0xeb400000)
    );
    println!(
        "Map geometry reviewed. Handoff CPU, live inputs and memory ownership remain unknown."
    );
}

#[test]
#[ignore = "requires the private FT57 observations including its LCD1620 control"]
fn replay_saved_runs() {
    let logs = path().join("logs");
    let ctrl = logs.join("FT56-LCD1620");
    let baseline = json(&ctrl.join("result.json"));
    assert_eq!(baseline["input"], "LCD1620");
    assert_eq!(baseline["volume_bytes"], 23_286_775_808_u64);
    // Model-only LBAs. Never interpret these as a phone partition map.
    let volume = Span::sized(0xe70000, baseline["volume_bytes"].as_u64().unwrap() / 512).unwrap();
    let check = |dir: &Path| {
        let r = json(&dir.join("result.json"));
        let log = text(&dir.join("storage.log"));
        assert_eq!(r["device_io"], false);
        assert_eq!(r["native_boot"], "not tested");
        assert_eq!(r["evidence_of_launchd_main"], false);
        assert_eq!(r["observed_entries"].as_array().unwrap().len(), 0);
        assert_eq!(r["verdict"], "PANIC");
        assert_eq!(r["hfsx_sha256"].as_str().unwrap().len(), 64);
        assert_eq!(r["hfsx_sha256"], baseline["hfsx_sha256"]);
        assert_eq!(r["volume_bytes"], baseline["volume_bytes"]);
        assert_eq!(r["storage_summary"], log.lines().last().unwrap());
        assert!(text(&dir.join("entries.log"))
            .lines()
            .any(|s| s.starts_with("LOW_HALF_TB EL0=0 ")));
        let t = replay(&log, volume).unwrap();
        println!("{} / {} | {t:?}", r["input"], r["cpu"]);
        (r, t)
    };
    let (_, counts) = check(&ctrl);
    assert_eq!(
        counts,
        Traffic {
            read: 317482,
            backing: 317391,
            overlay_reads: 56,
            other: 35,
            writes: 904
        }
    );
    let stages = text(&ctrl.join("stages.log"));
    assert!(stages.lines().any(|s| s == "end 8 load_dylinker 0"));
    assert!(stages.contains("end 4 exec_activate_image 0\npanic pending=3"));
    let mut ids = BTreeSet::new();
    let mut common = None;
    for flavor in ["development", "release"] {
        let mut pair = BTreeSet::new();
        for cpu in ["cortex-a35", "cortex-a76"] {
            let (r, counts) = check(&logs.join(flavor).join(cpu));
            assert_eq!(counts, Traffic::default());
            assert_eq!(r["cpu"], cpu);
            assert_eq!(r["input"], "FT57");
            assert_eq!(
                r["trace_order"],
                serde_json::json!([
                    "entry",
                    "arm_init",
                    "ConfigureIOKit",
                    "panic",
                    "panic_trap_to_debugger",
                    "sweet_early_panic"
                ])
            );
            let id = r["kernel_sha256"].as_str().unwrap();
            assert_eq!(id.len(), 64);
            pair.insert(id.to_owned());
            ids.insert(id.to_owned());
            let inputs = ["source_adt_sha256", "cmdline_sha256", "model_gpt_sha256"].map(|key| {
                let v = r[key].as_str().unwrap();
                assert_eq!(v.len(), 64);
                v.to_owned()
            });
            assert_eq!(common.get_or_insert(inputs.clone()), &inputs);
        }
        assert_eq!(pair.len(), 1);
    }
    assert_eq!(ids.len(), 2);
}
