// SPDX-License-Identifier: MIT
// This file is appended to an isolated copy for cargo test only.
#[cfg(test)]
#[test]
fn key2_43g_signed_offline() {
    use std::{env,fs,path::Path};
    use crate::gpu3d_amdgpu::{key2_standalone_bundle_ok, key2_ui_43f_ok};
    let bytes = |name: &str| fs::read(env::var_os(name).unwrap()).unwrap();
    let signed = bytes("K2_TEST_ADDON");
    let plain = bytes("FD512_UI_BUNDLE");
    let reference = bytes("FD512_KC");
    let linked = bytes("K2_TEST_MACHO");
    let runtime = env::var("K2_TEST_RUNTIME").unwrap();
    let folder = Path::new(&runtime).join("kernel");
    let ledger = folder.join("gpuaddon.cdhashes");
    fs::create_dir(&folder).unwrap();
    fs::write(folder.join("gpuaddon"), &signed).unwrap();
    assert!(crate::addon::runtime_addon(&runtime, Some("20F66")).is_none());
    fs::write(&ledger, bytes("K2_TEST_LIST")).unwrap();
    assert!(crate::addon::runtime_addon(&runtime, Some("20G811")).is_none());
    let addon = crate::addon::runtime_addon(&runtime, Some("20F66")).expect("20F66 addon rejected");
    assert_eq!(addon.blob, signed);
    assert_eq!(addon.cdhashes.len(),1);
    let hash = addon.cdhashes[0].iter().map(|v|format!("{v:02x}")).collect::<String>();
    assert_eq!(hash,env::var("K2_TEST_CDHASH").unwrap());
    println!("PASS runtime reader accepted 20F66 + CDHash {hash}, missing list and wrong build refused");
    let blob = Some(&signed[..]);
    assert!(key2_standalone_bundle_ok(blob));
    assert!(key2_ui_43f_ok(blob));
    for bad in [None, Some(&signed[..signed.len()-1]), Some(&plain[..])] {
        assert!(!key2_standalone_bundle_ok(bad));
        assert!(!key2_ui_43f_ok(bad));
    }
    println!("PASS standalone + compositor signed bundle gates; absent, truncated and unsigned refused");
    let start="oneios-hid16=1 oneios-gpu-metal=0";
    for (name,kc) in [("reference KC",&reference), ("candidate Mach-O",&linked)] {
        let mut args = start.to_string();
        let result = compositor43f(&mut args,4096,kc,true,8,true,blob);
        if name=="reference KC" {
            assert!(result.is_err());
            assert_eq!(args,start);
            println!("PASS {name}: {result:?}, default args preserved");
        } else {
            result.expect("candidate incompatible");
            assert_eq!(args,format!("{start} {MARKER} {UI_MARKER}"));
            println!("PASS {name}: both marker gates accepted in memory only (assumed 8 CPUs + KGSL)");
        }
    }
    for (ncpu,kgsl,room) in [(4,true,4096),(8,false,4096),(8,true,start.len())] {
        let mut args=start.to_string();
        assert!(compositor43f(&mut args,room,&linked,true,ncpu,kgsl,blob).is_err());
        assert_eq!(args,start);
    }
    println!("PASS 4 CPUs, absent KGSL, short boot args leave defaults unchanged");
}
