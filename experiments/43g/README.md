# BlackBerry KEY2 · 43G hosted graphics

This source experiment pairs a rebuilt hosted XNU collection with a locally signed OneiOSFreedrenoGL bundle for iOS 16.5 (20F66). It uses the 43F xnuhost and Linux KGSL path on the 64 GB BBF100. Native 16.7.16 is a separate project.

**Device status.** The retail KEY2 accepted the 43G boot image and reboot command. The display was reported dark on retry. The test has yet to establish a working Home Screen on this build, completed GPU work from the compositor, or any frame rate. Reaching Home on an earlier version and running a KGSL self-test are insufficient evidence. A USB disconnect during boot cannot distinguish a running guest from a stall.

## Run the portable checks

From the checkout root, with Rust 2021, a C11 compiler, Python 3 and a POSIX shell, run

```sh
sh experiments/43f/tests/check-bounds.sh
sh experiments/43g/tests/check.sh
```

The 43G checks exercise the log reader with synthetic inputs and build the actual log rate limiter from the Mesa delta. They need no phone, kernel, iOS SDK or network.

To inspect a single locally collected launch, keep the unredacted input outside the checkout. The reader prints counters only.

```sh
rustc --edition 2021 experiments/43g/session.rs -o /tmp/athena-session
/tmp/athena-session < "$SESSION_LOG"
```

| Signal | What it establishes |
| --- | --- |
| `paired=1` with the expected collection path | Init selected the trial collection and driver package. |
| `oneios-fd512: requesting OneiOSFreedrenoGL` with `and backboardd` | Guest GPU discovery requested the GLES driver for the compositor. |
| `K2F UI writes=` | The driver recorded a surface write after its preflight. The UI log has an independent limit so GLI setup cannot consume its three rows. |
| `ui_submit`, `ui_retired`, `ui_failed` | Cumulative compositor submissions, completions and errors within one KGSL sample. |
| `kgsl_backboardd` | Submission total at shutdown. This field alone cannot show completion. |

The reader requires a single launch, the paired collection, a positive UI write count and a coherent KGSL sample with completed UI work. It reports the discovery message separately. Check errors and compare against actual visible changes. Each write can cover several draws. Neither a GPU fence nor a write represents a scanned-out frame. A truncated log can miss positive evidence.

## Apply source changes in disposable trees

### Guest XNU and IOKit

The [OneiOS](https://github.com/akshaynexus/OneiOS) patch modifies only three hosted GPU files. The selection code checks the MSM capability data, device and chip IDs, guest profile and explicit opt-in flags. It keeps the stock choice when no opt-in is supplied. The second flag enables GLES discovery for the window server only after the first decision accepts FD512. The Metal path stays outside this experiment.

Set `ONEIOS_TREE` to a clean matching source tree. The manifest identifies the exact preimages. The policy test uses the staged GPU source in that checkout and compiles a mock around the patched decision functions.

```sh
set -eu
p="$PWD/experiments/43g"
tmp=$(mktemp -d)
(
  cd "$ONEIOS_TREE"
  sha256sum -c "$p/kernel/BASE.sha256"
  patch --batch --fuzz=0 -p1 < "$p/kernel/key2-fd-ca20-kernel.patch"
  python3 -IB "$p/tests/policy.py" "$tmp/policy.cpp"
  c++ -std=c++17 -Wall -Wextra -Werror -Ikernel/patches/oneios-hosted/gpu \
      "$tmp/policy.cpp" -o "$tmp/policy"
  "$tmp/policy"
)
```

The local hosted build used `oneios_hosted_defconfig` and the 24A446 kernel profile with the 20F66 guest image set. Follow the matching OneiOS hosted build and prelink procedures with your own inputs. Compare the resulting collection to a control built with the unmodified kernel. The local audit had 129 entries, 2,709 paired targets, 82 stubs, seven unpaired data targets and one absent target. The counts matched the control with zero audit failures. Both mapping completeness and runtime qualification remained false.

### Mesa and host

Apply the [43F Mesa and host patches](../43f/README.md#source-prerequisites) first. Then use the post-43F Mesa tree for the following delta.

```sh
set -eu
p="$PWD/experiments/43g"
(
  cd "$MESA_TREE"
  sha256sum -c "$p/mesa/BASE.sha256"
  patch --batch --fuzz=0 -p1 < "$p/mesa/receipts.patch"
)
python3 -IB "$p/tests/fixture.py" > "$tmp/receipts.c"
```

Rebuild the modified `view.c` and `log.c` in the same GL target. The optional generated fixture uses the 43F GLI harness with `-Wl,--wrap=ngl_logc`. In the software test, 768 writes produced rows 1, 256 and 512. The rate limiter dropped row 768. Three preflight writes and 771 empty flushes were excluded.

For this trial the rebuilt ARM64 executable received an ad hoc signature in the standard OneiOS development workflow. All 4,019 covered pages were verified locally, a deliberately corrupted page failed verification and the three bundle files survived repackaging. This is a PC integrity result. Acceptance by the device is still under investigation.

`host/gate.rs` is a test-only fragment for an isolated copy of the 43F host source. Append it once to `runtime/xnuhost/src/session/key2_fd.rs` in that copy. Provide locally generated test fixtures via the environment.

| Variable | Input |
| --- | --- |
| `K2_TEST_ADDON`, `K2_TEST_LIST`, `K2_TEST_CDHASH` | Signed development package, its matching digest list and the expected lowercase digest |
| `FD512_UI_BUNDLE`, `FD512_KC` | Unsigned 43F package and stock reference collection |
| `K2_TEST_MACHO` | Test collection with both discovery markers |
| `K2_TEST_RUNTIME` | New empty temporary directory for this run |

```sh
cat "$p/host/gate.rs" >> "$HOST_TREE/runtime/xnuhost/src/session/key2_fd.rs"
export K2_TEST_RUNTIME="$(mktemp -d)"
(
  cd "$HOST_TREE/runtime"
  cargo test --locked -p xnuhost --lib key2_43g_signed_offline -- --test-threads=1
  cargo test --locked -p xnuhost --lib key2_screen_43f -- --test-threads=1
)
```

The three offline tests cover a missing digest list, wrong build, truncated or unsigned package, old collection, reduced CPU count, missing KGSL and insufficient argument space. They model the host decision with eight logical CPUs and a ready KGSL device.

### Init integration

`boot/from-43f.patch` and `boot/pair43g.h` require the separate 43F lab init sources identified by `boot/BASE.sha256`. The patch selects an isolated writable state and retains the read-only System mount. It pins the exact three files and rejects unexpected directory entries, links and incompatible ownership or mode. Generate the local include only from previously validated inputs in a private workspace.

```sh
(
  cd "$INIT_TREE"
  sha256sum -c "$p/boot/BASE.sha256"
  patch --batch --fuzz=0 -p1 < "$p/boot/from-43f.patch"
  cp "$p/boot/pair43g.h" .
  python3 -IB "$p/boot/package_header.py" "$GRAPHICS_DIR" > package43g.h
)
```

The directory must contain only `kernel.kc`, `kernel/20F66/gpuaddon` and `kernel/20F66/gpuaddon.cdhashes`. A pinned digest only checks that the selected inputs have stayed identical. Keep normal platform and signing checks enabled.

## Test scope and attribution

The policy tests covered 720 selection combinations and 8,640 simulated starts. QEMU exercised the RAM self-test, disposable writable storage, read-only storage and missing storage. It ran neither a live iOS session nor a physical Adreno 512. The matching lab forks, SDK, device state, signing inputs, firmware and installable images remain outside this repository.

See [OneiOS GPU documentation](https://github.com/akshaynexus/OneiOS/blob/main/docs/gpu.md) for the KGSL SVM fallback and iOS 16.5 GLES path. [sanrobin's SweetMetal](https://github.com/sanrobin/ios-lavender/blob/lavender/tools/ios/SweetMetal.m) informed the render-pass experiments in 43F. This branch uses GLES via the hosted bridge. See [kernel license](kernel/LICENSE), [Mesa notices](mesa/NOTICE) and [host license](../43f/host/LICENSE).
