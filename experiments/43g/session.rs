// SPDX-License-Identifier: MIT
//! Inspect one sanitized 43G launch from stdin. Never print input lines.
//! Completions count GPU jobs. They cannot establish visible frame rate.
use std::io::{self, BufRead};

const START: &str = "KEY2 43G want=";
const PAIR: &str = "KEY2 43G want=1 paired=1 active_kc=/state/graphics43g/kernel.kc";

#[derive(Default, Debug)]
struct Session {
    paired: bool,
    requested: bool,
    writes: u64,
    submitted: u64,
    retired: u64,
    failed: u64,
    backboardd: u64,
    completion: bool,
}

impl Session {
    fn observed(&self) -> bool {
        self.paired && self.writes > 0 && self.completion
    }
}

fn count(field: &str, key: &str) -> Option<u64> {
    let digits = field.strip_prefix(key)?;
    digits
        .bytes()
        .all(|b| b.is_ascii_digit())
        .then(|| digits.parse().ok())?
}

fn inspect(reader: impl BufRead) -> Result<Session, &'static str> {
    let mut s = Session::default();
    let mut launched = false;
    for bytes in reader.split(b'\n') {
        let bytes = bytes.map_err(|_| "input read failed")?;
        let line = String::from_utf8_lossy(&bytes);
        if line.contains(START) {
            if launched || line.matches(START).count() != 1 {
                return Err("multiple launches, split the input first");
            }
            launched = true;
            s.paired = line.trim_end().ends_with(PAIR);
            continue;
        }
        if !launched {
            continue;
        }
        s.requested |= line.contains("oneios-fd512: requesting OneiOSFreedrenoGL")
            && line.contains("and backboardd");
        if let Some((_, body)) = line.split_once("K2F UI writes=") {
            let mut fields = body.split_ascii_whitespace();
            if let (Some(n), Some(kib)) = (fields.next(), fields.next()) {
                if count(kib, "total_copy_KiB=").is_some() {
                    s.writes = s.writes.max(count(n, "").unwrap_or(0));
                }
            }
        }
        if !line.contains("kgsl-svm:") && !line.contains("kgsl-svm fences ") {
            continue;
        }
        let field = |key| line.split_ascii_whitespace().find_map(|f| count(f, key));
        s.backboardd = s.backboardd.max(field("kgsl_backboardd=").unwrap_or(0));
        // Require all UI counters in one sample. Shutdown totals and
        // self-tests cannot supply missing evidence from another line.
        if let (Some(sent), Some(done), Some(errors)) = (
            field("ui_submit="),
            field("ui_retired="),
            field("ui_failed="),
        ) {
            s.submitted = s.submitted.max(sent);
            s.retired = s.retired.max(done);
            s.failed = s.failed.max(errors);
            s.completion |= done > 0 && done <= sent && errors <= sent - done;
        }
    }
    if !launched {
        return Err("missing 43G launch marker");
    }
    Ok(s)
}

fn main() -> Result<(), &'static str> {
    let s = inspect(io::stdin().lock())?;
    println!("paired={} requested={} driver_writes={} ui_submit={} ui_retired={} ui_failed={} kgsl_backboardd={} ui_gpu_completion_observed={}",
        s.paired,s.requested,s.writes,s.submitted,s.retired,s.failed,s.backboardd,s.observed());
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    const WRITE: &str = "K2F UI writes=1 total_copy_KiB=23";
    const JOB: &str = "gpu: kgsl-svm: KEY2 UI final ui_submit=6 ui_retired=4 ui_failed=1";

    #[test]
    fn good_sample_with_binary_noise() {
        let mut bytes = vec![0xff, b'\n'];
        bytes.extend(format!("{PAIR}\r\n{WRITE}\n{JOB}").as_bytes());
        let s = inspect(&bytes[..]).unwrap();
        assert!(s.observed());
        assert_eq!(s.failed, 1);
        let periodic = JOB.replace(
            "kgsl-svm: KEY2 UI final",
            "12 s host: kgsl-svm fences 7, ...;",
        );
        assert!(inspect(format!("{PAIR}\n{WRITE}\n{periodic}").as_bytes())
            .unwrap()
            .observed());
    }

    #[test]
    fn reject_multiple_or_missing_launches() {
        for text in [
            format!("{PAIR}\n{PAIR}"),
            format!("{PAIR}{PAIR}"),
            JOB.to_string(),
        ] {
            assert!(inspect(text.as_bytes()).is_err());
        }
    }

    #[test]
    fn ignore_previous_jobs_and_wrong_kernel() {
        for text in [
            format!("{JOB}\n{PAIR}\n{WRITE}"),
            format!("{PAIR}.old\n{WRITE}\n{JOB}"),
            format!("{WRITE}\n{PAIR}\n{JOB}"),
            format!("{PAIR}\n{JOB}"),
        ] {
            assert!(!inspect(text.as_bytes()).unwrap().observed());
        }
    }

    #[test]
    fn reject_selftest_or_incoherent_sample() {
        for job in [
            "kgsl_selftest=4 kgsl_backboardd=0",
            "ui_submit=2 ui_retired=0 ui_failed=2",
            "ui_submit=1 ui_retired=2 ui_failed=0",
            "ui_submit=2 ui_retired=2 ui_failed=1",
            "ui_submit=4\nkgsl-svm: ui_retired=1 ui_failed=0",
            "ui_submit=4 ui_retired=1x ui_failed=0",
        ] {
            let test = format!("{PAIR}\n{WRITE}\nkgsl-svm: {job}");
            assert!(!inspect(test.as_bytes()).unwrap().observed());
        }
    }
}
