# BlackBerry KEY2 · Athena

Experiments with iOS on the Snapdragon 660 BlackBerry KEY2 (BBF100, 64 GB). **Earlier hosted builds reached the Home Screen on a physical KEY2.** This repository contains source, patches and tests. Boot images, Apple system files, device firmware and installation kits are excluded.

## Device results

| Path | Build | Observed on a KEY2 | Still open |
| --- | --- | --- | --- |
| Hosted iOS 16.5 (20F66) | 42Q3Z | The retail phone reached Home after restoring the guest display size to 1080 × 1700 on a copy of Data. | Repeat the cold boot and measure time to first interaction. |
| Hosted iOS 16.5 | 43B | Home appeared. Swiping felt slower than on 42Q3Z in the tester’s comparison. | Measure input latency and frame delivery under the same conditions. |
| Hosted iOS 16.5 | [43G](experiments/43g/README.md) | The retail phone accepted the boot image. The screen stayed dark on retry. | Confirm Home and collect evidence of compositor work on Adreno 512. |

These are observations from individual test runs. The 1080 × 1700 guest setting belongs to the hosted experiment. The physical panel is 1080 × 1620.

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

## Contributing

The most useful comparison is a repeatable 42Q3Z boot and a 43G boot on the same BBF100 variant. For each run, record the build, guest display dimensions, time to the first visible interface and time to the first successful tap. If the display goes dark, record the last visible milestone and whether it reappears.

For graphics work, include sanitized counters from the [single-session reader](experiments/43g/README.md). For touch input, distinguish a missed tap, a long press and a swipe that stops between pages. Keep firmware, device identifiers, raw logs, screenshots, signing material and private inputs out of the repository.

See [source references and credits](REFS.md) and the [contribution guide](AGENTS.md).
