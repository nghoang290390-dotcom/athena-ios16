# Athena contributor guide

Target BlackBerry KEY2 (athena, BBF100, SDM660). Reject the KEY2 LE, Smartisan, Passport and any unverified target. Preserve Android, recovery and user data. Never unlock, flash, wipe or repartition without specific prior approval. Do not copy device images, vendor components, personal identifiers, signing material or raw logs into this project. Preserve existing platform protection and self-tests.

## Implementation

Use Rust for new logic. Restrict C and C++ to XNU, IOKit, existing native patches or vendor ABI boundaries. Python is for small development scripts only. Use existing crates via Cargo and standard crates for standard formats. Never wrap, invoke, parse output from, or forward to the dispatchers of op10tool or oneios-tool. Document existing standalone commands for manual use. Introduce a CLI only for a genuinely different workflow.

- The production library uses only core. Keep the pure no_std checks in src/lib.rs independent of host utilities. The host test calls serde_json 1.0.157 via serde_json::from_str and Value, then reconciles the project-specific storage records. Keep Cargo.lock. Run the checks in README with both upstream binaries absent from PATH.
- For future native PC diagnostics, use std::net::UdpSocket for a confirmed read-only console. Inspect iOSPlus10 at 146e889430bab755329dde7104cc0fa002f44bfb, tools/op10tool/src/bootlog.rs and ctl.rs as protocol references. The binary-only tool is not a library. Do not write to a phone partition for logs.
- If needed, import only a matching host library from https://github.com/akshaynexus/OneiOS at rev 663d8539c8da5ab307489a5d1e69324bf86ccffe. Use oneios-ksym panic::blocks and Index::resolve for compatible symbolized traces, oneios-ios macho::MachO::parse for compatible binaries and oneios-prelink build::build or image::Image only for a supported collection. Check target support and licenses before adding dependencies. These packages are not linked today.
- For a separate hosted experiment use oneios-phone phone::stage and log::log, oneios-log parse::parse and oneios-kernel hosted_build::run only for their documented hosted inputs. Do not feed Athena QEMU traces to the xnuhost parser. Check exact hardware, firmware and runtime first.
- See REFS.md for source revisions and licensing. Preserve upstream notices and credit. Use GPL material as reference unless reuse terms have been reviewed.

## iOSOnAnd tracker

Repository nghoang290390-dotcom/athena-ios16. Catalog model bbf100. Look up the current BlackBerry KEY2 page at https://hackios.appaiproxy.com before any action. Use only a verified slug returned for this device and the matching repository. Never substitute a donor slug.

Follow [.claude/skills/iosonand-tracker/SKILL.md](.claude/skills/iosonand-tracker/SKILL.md). Current upstream is https://hackios.appaiproxy.com/SKILL.md. Keep cli.mjs outside Git, read it and record its SHA-256 before use. Re-read any changed version.

Ask once for update and release preferences. Keep them in ~/.config/iosonand/agent-prefs.json outside the checkout, keyed by the actual OWNER/REPO and confirmed slug. Default to asking first. Read before writing. Show the precise commands, details and public evidence when approval is required. Ask separately for each image or video with its exact file and caption regardless of preferences. Never send secrets, vendor files or personal data. Do not change a manually set result without permission. After a device boot or release, follow the saved choices and verify any written record. Host checks do not authorize a hardware success claim.
