# Reproducible references for Athena

Checked on 2026-12-28. This is a clean, independent research repository. Each entry identifies a comparison source, not a dependency or a claim of hardware support. Branches are navigation hints. Use the commit IDs to reproduce this review.

| Repository | Ref | Pinned source | Scope |
| --- | --- | --- | --- |
| Dreaminko/osborn-ios16 | main | [`4e9dc35e1a77ee2a86582c99e15aa3e6a5f4a365`](https://github.com/Dreaminko/osborn-ios16/tree/4e9dc35e1a77ee2a86582c99e15aa3e6a5f4a365) | Native SDM660 reference. docs/HARDWARE-OSBORN.md Phase 5C supersedes the earlier README progress line. drivers/gpu/LavenderGPU.cpp, tools/sweetgl/sweet_drm.c, docs/BOOT.md and patches 0800–0802. No binaries or driver code imported. |
| Dreaminko/osborn-ios16 | main | [`084bd537514d7c84d42f77836f3d0b4de3eb451f`](https://github.com/Dreaminko/osborn-ios16/tree/084bd537514d7c84d42f77836f3d0b4de3eb451f) | Phase 5A reference used in the earlier Athena lab. Preserve as a separate comparison. |
| NAANG360/lavender-ios16 | main | [`6fa92169370c7d81cc5d736157565b218e9fc1d4`](https://github.com/NAANG360/lavender-ios16/tree/6fa92169370c7d81cc5d736157565b218e9fc1d4) | Osborn parent. docs/WHAT-WORKS.md and README.md, FD512, MDP5, WCN3990. Not the UniXNU-Lavender port. |
| apple-oss-distributions/xnu | xnu-8796.141.3 | [`1b191cb58250d0705d8a51287127505aa4bc0789`](https://github.com/apple-oss-distributions/xnu/tree/1b191cb58250d0705d8a51287127505aa4bc0789) | Darwin 22 reference. bsd/sys/reason.h, bsd/kern/mach_loader.h and pexpert/arm/pe_identify_machine.c. |
| nghoang290390-dotcom/android_device_blackberry_athena | lineage-24.0 | [`f2bbd252301ecbbe37dc3fd5bda3421a68e524c6`](https://github.com/nghoang290390-dotcom/android_device_blackberry_athena/tree/f2bbd252301ecbbe37dc3fd5bda3421a68e524c6) | BoardConfig.mk, athena-perf_defconfig selection. |
| nghoang290390-dotcom/android_device_blackberry_sdm660-common | lineage-24.0 | [`1958529c43cc562e30bfc6cdfacb01f0220bcd3a`](https://github.com/nghoang290390-dotcom/android_device_blackberry_sdm660-common/tree/1958529c43cc562e30bfc6cdfacb01f0220bcd3a) | BoardConfigCommon.mk, AArch64 and Qualcomm Bluetooth. |
| nghoang290390-dotcom/android_kernel_blackberry_sdm660-4p19 | lineage-24.0 | [`6b72c7a947568c8c2a73b2cd3b32f8eb5abab7da`](https://github.com/nghoang290390-dotcom/android_kernel_blackberry_sdm660-4p19/tree/6b72c7a947568c8c2a73b2cd3b32f8eb5abab7da) | Board source and KGSL. See paths below. |
| torvalds/linux | v6.18 | [`7d0a66e4bb9081d75c82ec4957c50034cb0ea449`](https://github.com/torvalds/linux/tree/7d0a66e4bb9081d75c82ec4957c50034cb0ea449) | drivers/gpu/drm/msm/adreno/a5xx_catalog.c and a5xx_gpu.c. A512 GMEM and firmware names. |
| Project-Silicium/Mu-Silicium | main | [`afbb34fc538b63ded6b767e644f800c55313e854`](https://github.com/Project-Silicium/Mu-Silicium/tree/afbb34fc538b63ded6b767e644f800c55313e854) | Status.md and repository paths. No matching KEY2, bbf100 or Athena board found in this snapshot. |
| UniXNU/UniXNU | main | [`32f40716dffe7b051b6412dc8330e80bb00a63ca`](https://github.com/UniXNU/UniXNU/tree/32f40716dffe7b051b6412dc8330e80bb00a63ca) | devices.toml and components.toml. Device registry pins can lag individual repositories. |
| appleiPodTouch4/unixnu-r11 | main | [`6df0bfd7e5e896e370281ff8b6c974f07182f508`](https://github.com/appleiPodTouch4/unixnu-r11/tree/6df0bfd7e5e896e370281ff8b6c974f07182f508) | board.toml, feeds.toml, soc/soc.toml, porting.toml, scripts/gen-r11-metal-plugin.py. A512 B4/B5 differ. |
| huhaitao1136-cpu/unixnu-r11 | main | [`30125bf6e308d8944cf5b575b027f6666a0d8daa`](https://github.com/huhaitao1136-cpu/unixnu-r11/tree/30125bf6e308d8944cf5b575b027f6666a0d8daa) | Earlier independent R11 registry entry. Measured board inputs, no proof here of a home screen. |
| qine233/UniXNU-clover | sheng-port | [`be92441e4b35864ed2ee2d9ba2a6f92e416aa229`](https://github.com/qine233/UniXNU-clover/tree/be92441e4b35864ed2ee2d9ba2a6f92e416aa229) | README, board.toml, feeds.toml. eMMC, APFS and compositor experiments. Registry reports invalid porting record. |
| doufujun/UniXNU-clover | main | [`4610103924eea4e8f6a607e52b6ea99ede776b5f`](https://github.com/doufujun/UniXNU-clover/tree/4610103924eea4e8f6a607e52b6ea99ede776b5f) | Second Mi Pad 4 repository, registry pin only. |
| Chromitsune/UniXNU-Lavender | main | [`1462374c61308e9b6dce0bb6a3fd7dc0add08fb9`](https://github.com/Chromitsune/UniXNU-Lavender/tree/1462374c61308e9b6dce0bb6a3fd7dc0add08fb9) | UEFI payload test. No XNU handover assumed. |
| 1359352487-droid/meizu15-unixnu | main | [`e735533edb7358a9b1f7a6063a4efd2ecfd21351`](https://github.com/1359352487-droid/meizu15-unixnu/tree/e735533edb7358a9b1f7a6063a4efd2ecfd21351) | Meizu 15. README reports test PID 1 in a RAM disk, not Apple launchd. |
| CHmojin/h7000-unixnu | main | [`f675596be84d3527668b742ce4f57b88f4dd6e85`](https://github.com/CHmojin/h7000-unixnu/tree/f675596be84d3527668b742ce4f57b88f4dd6e85) | BBK S5. Source and porting record only. |
| UniXNU/LLM-Docs | main | [`69961354ebe76eb87442188f8d9b1fbaa55d3128`](https://github.com/UniXNU/LLM-Docs/tree/69961354ebe76eb87442188f8d9b1fbaa55d3128) | NativeMetal A740 / SM8550 design reference only. |
| EminT01/ios-tulip | main | [`f126b761ccf8448c45007634d5136da089c84443`](https://github.com/EminT01/ios-tulip/tree/f126b761ccf8448c45007634d5136da089c84443) | Nearby Adreno 509 / SDM636 reference, not an A512 driver. |
| hectorpro587/darwin-ocean | vince | [`208510810f6a7f17fa2686403b513e19fa008f63`](https://github.com/hectorpro587/darwin-ocean/tree/208510810f6a7f17fa2686403b513e19fa008f63) | Adreno 506, independent GLES example. |
| akshaynexus/OneiOS | main | [`663d8539c8da5ab307489a5d1e69324bf86ccffe`](https://github.com/akshaynexus/OneiOS/tree/663d8539c8da5ab307489a5d1e69324bf86ccffe) | Hosted alternative. devices.json, docs/porting.md, docs/gpu.md, docs/booter.md, tools/oneios-tool/crates. |
| akshaynexus/iOSPlus10 | main | [`146e889430bab755329dde7104cc0fa002f44bfb`](https://github.com/akshaynexus/iOSPlus10/tree/146e889430bab755329dde7104cc0fa002f44bfb) | NEGRONI patches 0360 and 0367, README-{bootlog,panic,usb}.md, docs/usb-network.md, scripts/debug/usblog.sh. UFS bootlog is not an Athena storage design. |
| dipa-studio/ios-sweet | main | [`45263bee51df4a0f55cdf9c649af886399488ddb`](https://github.com/dipa-studio/ios-sweet/tree/45263bee51df4a0f55cdf9c649af886399488ddb) | Shim lineage. Never apply its userdata workflow to this device. |
| oosexgang/hakios-xnu-kernel | common | [`af2c28996adea7dabcc63fe323a8170e1e8b9dd3`](https://github.com/oosexgang/hakios-xnu-kernel/tree/af2c28996adea7dabcc63fe323a8170e1e8b9dd3) | Different boot prerequisites. |
| akshaynexus/iOSOnAnd | main | [`2e92d169ca111cd2d8003280002f7df401b28578`](https://github.com/akshaynexus/iOSOnAnd/tree/2e92d169ca111cd2d8003280002f7df401b28578) | Tracker CLI and tracker instructions. Node CLI stays outside this tree. |

The Mi 6X entry for `gs240333/UniXNU-wayne` at `621f51e5927cef421b7fe83a420e3b7e9c523149` is catalog-only. The source fetch returned 404. Do not rely on it for driver behaviour.

## What to check in the BlackBerry kernel

Start at `arch/arm64/boot/dts/vendor/qcom/sdm660-internal-codec-mtp-athena.dts`. Follow `sdm660-bbry-athena.dtsi`, `sdm660-internal-codec.dtsi`, `sdm660.dtsi` and `sdm660-gpu.dtsi`. Compare `arch/arm64/configs/athena-perf_defconfig` and `drivers/gpu/msm/adreno-gpulist.h`. The declarations must be checked against the active hardware before any physical I/O.

## Provenance

The Rust logic is original. Android/Linux drivers are references under their own terms. Osborn's MIT notice covers original documentation and scripts, with separate terms for dependencies. UniXNU and the R11 tree carry BSD-2-Clause-Patent notices. Apple XNU has its own APSL license. No license to redistribute firmware, OS images or other projects' code is assumed. The tracker integration file is the unmodified file provided for repository installation by iOSOnAnd.

[Tracker](https://hackios.appaiproxy.com) · [GPU guide](https://hackios.appaiproxy.com/docs/gpu-drivers) · [Rust packages](https://hackios.appaiproxy.com/docs/rust-crates) · [UniXNU GPU](https://unixnu.com/porting/gpu) · [Mesa Freedreno](https://docs.mesa3d.org/drivers/freedreno.html)

CLI SHA-256 `ef4213b1f411c1ed352ef82655457b9605c584076d7571480976b1a5168e71ff`
Tracker instructions SHA-256 `c8dbe566b5c2bcaeaed852efea7a41990985847cd623eb93780f7d46e9b825b0`
