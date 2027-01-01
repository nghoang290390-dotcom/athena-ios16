# BlackBerry KEY2 · Athena

Experiments with iOS on the Snapdragon 660 BlackBerry KEY2 (BBF100, 64 GB). **Earlier hosted builds reached the Home Screen on a physical KEY2. Native boot is still at the storage stage.** This repository contains source, patches and tests. Boot images, Apple system files, device firmware and installation kits are excluded.

## Device results

| Path | Build | Observed on a KEY2 | Still open |
| --- | --- | --- | --- |
| Hosted iOS 16.5 (20F66) | 42Q3Z | The retail phone reached Home after restoring the guest display size to 1080 × 1700 on a copy of Data. | Repeat the cold boot and measure time to first interaction. |
| Hosted iOS 16.5 | 43B | Home appeared. Swiping felt slower than on 42Q3Z in the tester’s comparison. | Measure input latency and frame delivery under the same conditions. |
| Hosted iOS 16.5 | [43G](experiments/43g/README.md) | The retail phone accepted the boot image. The screen stayed dark on retry. | Confirm Home and collect evidence of compositor work on Adreno 512. |
| Native iOS 16.7.16 (20H392) | SR01, separate local build | XNU displayed its console at 1080 × 1620 and detected the microSD card. It reported no partition table, then stopped at `sdroot0 unavailable`. | Verify that XNU finds the root partition on a prepared card. Native Home remains unconfirmed. |

These are observations from individual test runs. The 1080 × 1700 guest setting belongs to the hosted experiment. The physical panel is 1080 × 1620. The separate SR01 build and its card image are outside this repository.

## Hosted iOS 16.5 · Adreno 512

Linux manages the KEY2 hardware. Hosted XNU communicates with Linux through `xnuhost`. The graphics experiment tests OpenGL ES through Freedreno and Linux KGSL. **Hardware acceleration of the iOS interface and delivered FPS remain unverified.**

1. Start with the [43F Mesa and xnuhost patches](experiments/43f/README.md).
2. Use the [43G patches and test instructions](experiments/43g/README.md) for FD512 discovery, compositor counters and the Rust log reader.
3. For a single boot, compare `paired`, `ui_submit`, `ui_retired`, `ui_failed` and visible screen changes. A completed GPU job alone cannot establish a displayed frame. Report time to Home separately from swipe responsiveness.

Run the portable tests with a C11 compiler, a POSIX shell, awk, Python 3 and Rust 2021. These tests exercise the code on the development machine. They cannot measure the phone’s frame rate.

```sh
sh experiments/43f/tests/check-bounds.sh
sh experiments/43g/tests/check.sh
```

## Native iOS 16.7.16 · 20H392

The native track contains a host-tested Rust board library and QEMU trace checker. It has not established native XNU handoff through Apple launchd to Home on a physical KEY2.

### Archived QEMU result · 2026-12-28

| Archived QEMU experiment | Last useful observation | Sectors read from the root backing image |
| --- | --- | ---: |
| FT56 LCD1620 · Cortex-A76 | Dynamic loader processing returned successfully. The run then stopped with EXEC 0x0e, WRONG_PLATFORM. No entry in the monitored user code. | 317,391 |
| FT57 · development and release · Cortex-A35 and A76 | Four panics after ConfigureIOKit, before StartIOKitMatching. No storage requests. | 0 in each |

The FT56 control in FT57 has identical result, entry, stage and storage files to the earlier archive. It counts once. Replaying CMD17/18 reads and CMD24/25 writes in order accounts for all 317,482 sectors read. Of these, 317,391 came from the root backing image, 56 from the RAM overlay and 35 from outside the volume. There were 904 sector writes to the simulated overlay. None of this is traffic from a physical eMMC.

The FT57 failure is earlier. Kernel, prelink, device description and command line differ between the two generations. Keep the FT56 control. Vary one build input at a time, preserve diagnostics and platform checks, and first recover normal I/O and the previous loader milestone. Require a separately observed entry and continued execution before reporting Apple PID 1. An independent test program reporting PID 1 does not meet that criterion.

## Build and verify

The library has no runtime dependencies, OS calls or unsafe blocks. Install the Rust targets listed below with your normal toolchain. The only direct test dependency is serde_json. The checks do not require a phone or either upstream CLI.

```sh
cargo check --locked --lib --target aarch64-unknown-none
cargo check --locked --lib --target aarch64-unknown-linux-gnu
cargo test --locked
cargo clippy --locked --all-targets -- -D warnings
```

The default suite has 13 tests. Two additional tests require the private FT57 observation directory. With that directory outside this checkout, set `ATHENA_FT57` to the directory containing `board/inputs` and `logs`, then run the following command.

```sh
cargo test --locked --test replay -- --ignored --nocapture
```

The second suite reads only the RAM and CPU records plus selected QEMU text logs and result summaries. It does not start a guest. On the original lab observations both additional tests passed. An archive that reaches a different stage should be kept separately and reviewed before updating the test expectations.

## Native port plan

The board library uses [Osborn](https://github.com/Dreaminko/osborn-ios16/tree/4e9dc35e1a77ee2a86582c99e15aa3e6a5f4a365) as its primary native design reference. The separate SR01 device experiment draws on [sanrobin/ios-lavender](https://github.com/sanrobin/ios-lavender). Its XNU 8796, Gold cores, eMMC, MDP5 and A512 are a close match. The repository here has independent history. [REFS.md](REFS.md) records the commits, upstream credits and alternative ports. No Android or vendor code is bundled.

1. Confirm the BBF100 variant, current firmware, kernel, OEM setting and temporary boot capability on the intended unit. Exclude KEY2 LE. A custom Android boot and an unlocked loader do not demonstrate temporary boot of this payload. Mu-Silicium support is unconfirmed. No unlock, flash or wipe is part of this project.
2. Keep the 16 KiB test profile on compatible Gold affinities 0x100 through 0x103. Verify the live entry CPU, 19.2 MHz timer, GICv3, ownership of the RAM window, active DMA and a recovery path before any hardware run. The test interval [0xa4000000, 0xe4000000) avoids the recorded reservations. The Osborn interval overlaps one at 0xeb400000. Neither a gap in a map nor nominal 6 GB capacity grants ownership.
3. Start with virtual serial and RAM diagnostics. Validate an Athena-specific DWC3 CDC-NCM console before relying on UDP 5140. Keep partition-backed logging off. Osborn's log ring writes to system. NEGRONI's persistent log targets UFS. Do not assume support for UDP 5141. Preserve a bounded in-memory panic trace and a local PC log. A disconnect is inconclusive.
4. Prove a static 1080 × 1620 test image with measured address, format and pitch. A tightly packed 32-bit frame is 6,998,400 bytes. At 4,352 bytes per row it needs 51,840 more. Use a read-only root image and disposable RAM overlay. The donor's recovery image, partition numbers and userdata installation are incompatible with the data-preservation goal.
5. Confirm the active panel and controller. Athena's device source describes a Synaptics screen at QUP4 address 0x70, capacitive keyboard at QUP1 address 0x20, and a mechanical STMPE keypad at QUP1 address 0x40. The donor's screen address is 0x4b. Test side keys, Home and keyboard gestures separately. Software roles are implemented here, no live I2C transfer is performed.
6. Start with software display. For GLES, inspect the FD512 path through sweetgl, sweet_drm, LavenderGPU, completed fences, and known-pixel readback before scanout. The A512 chip ID agrees at 0x05010200. KGSL and upstream MSM declare 272 KiB GMEM, whereas Osborn's selector 15 reports 512 KiB. Resolve this on the actual target before enabling that path. Check SMMU mappings, clocks, resets, firmware compatibility and allocator bounds. GPU, GLES, Metal and HEVC remain independently unknown. No FPS claim.
7. Test WCN3990 Wi-Fi association, DHCP and transfer separately from Bluetooth, modem calls and cellular data. For audio verify internal MSM/PMIC routing, TFA98xx speaker and AK4376 DAC independently. Battery, thermal reporting, camera and HEVC each need their own device evidence.

## Scope

The table above summarizes observations on physical phones. The archived QEMU section describes simulated hardware. When reporting a result, name the device variant, boot path, build and last visible milestone. Include sanitized counters or timing data when available. Keep private inputs, raw logs, credentials, firmware, device trees, screenshots and identifiers out of version control. Review the exact device, build and public evidence before reporting a change. See [AGENTS.md](AGENTS.md) for contribution and tracker rules.
