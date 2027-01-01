# Adreno 512 and the KEY2 hosted compositor · 43F

This experiment targets the 64 GB BlackBerry KEY2 (BBF100, SDM660) running the hosted iOS 16.5 build 20F66. The native XNU experiments at the repository root are independent. Earlier hosted trials reached the Home Screen. **43F has only been tested on a PC.** There is no installable release here.

## Try the portable test

From the root of this checkout, use a POSIX shell, awk and a C11 compiler.

```sh
sh experiments/43f/tests/check-bounds.sh
CC=clang sh experiments/43f/tests/check-bounds.sh
```

The runner extracts the actual damage functions from the Mesa patch into a temporary directory. Minimal fixtures implement the GL state those functions inspect. It tests clipping, integer overflow, changes of writer, externally modified surfaces, partial updates and safe full-surface fallback. It checks byte counts only. Testing the actual pixel data requires the GLI test harness described below.

## What changed

* **Mesa GLI** tracks a conservative union of scissor rectangles between writes and flushes, including disjoint updates. It uses the row stride reported by each side. An uncertain context, inconsistent viewport state or incompatible framebuffer requests a full copy. The code records failed writes for retry and checks external IOSurface changes.
* **Drawable lifetime** detaches a previously presented CAEAGLLayer drawable when a replacement is absent or cannot bind. The renderer can acquire the next valid drawable without writing into an already queued frame.
* **Driver preflight** adds a clipped clear through the active GLI handler. It checks both the modified region and preserved exterior. Only the standalone probe runs the small Objective-C attachment and layer exercise. It handles a limited set of BGRA operations and does not implement the Metal API.
* **xnuhost** supports an opt-in compositor path and records KGSL completion metrics. A separate probe can exercise graphics discovery before attempting to use the compositor. The default profile remains unchanged. Both paths keep normal platform validation.

The reference for the render pass design is [SweetMetal in sanrobin/ios-lavender](https://github.com/sanrobin/ios-lavender/blob/main/tools/ios/SweetMetal.m#L2226-L2255). Here the host owns the Linux KGSL interface. The guest uses its GLI driver through the OneiOS bridge.

## PC measurements

For the software-rendered comparison, the same 12 GLI updates targeted a 1080 × 1700 BGRA IOSurface with 4,352 bytes per row. Three were full-frame updates. Nine had scissor bounds. Both runs compared 22,032,000 pixels with a reference and checked row padding. The counter covers bytes written back to IOSurface only.

| Case | Full copy | 43F |
| --- | ---: | ---: |
| One 1080 × 80 strip | 7,344,000 B | 345,600 B |
| Twelve synthetic updates | 88,128,000 B | 27,343,008 B |

That workload reduced writeback by about 69%. Full-frame drawing can still cost the same. This experiment provides no frame rate, touch latency, boot time or power measurement. The non-rasterizing FD512 model deliberately returned an empty image and failed the pixel preflight as required. It cannot establish device acceleration.

## Source prerequisites

These diffs require the existing KEY2 forks of the OneiOS GL target and xnuhost. A stock Mesa or OneiOS checkout lacks KEY2-specific source. Use the two `BASE.sha256` manifests to identify matching source trees. The public bounds test is independent of those trees. Work in disposable copies. Set `MESA_TREE` and `HOST_TREE` to those copies.

```sh
set -eu
p="$PWD/experiments/43f"
(
  cd "$MESA_TREE"
  sha256sum -c "$p/mesa/BASE.sha256"
  patch -p1 --batch --fuzz=0 < "$p/mesa/43f-driver.patch"
  test ! -e src/gallium/targets/oneios-gl/athena43f
  cp -R "$p/mesa/athena43f" src/gallium/targets/oneios-gl/
)
(
  cd "$HOST_TREE"
  sha256sum -c "$p/host/BASE.sha256"
  for patchfile in host-q-43c.patch probe-43f.patch ui-43f.patch
  do
    patch -p1 --batch --fuzz=0 < "$p/host/$patchfile"
  done
)
```

Rebuild the target's `surface.c`, `gl_core.c` and `view.c` in the same arm64 iOS 16.5 Mesa build. Compile `athena43f/fixture.m` and `athena43f/sweet_adapter.m` with the matching SDK, include the GL target directory and link libobjc. The driver already includes the two extra C files through `gl_core.c`. The sources retain [the GL target notices](mesa/NOTICE) and [OneiOS license](host/LICENSE).

The local GLI tests use separate executables in place of the harness main. They depend on the target's test headers, host IOSurface fixtures and Mesa internal headers. Use `ONEIOS_GL_SOFTPIPE=1 ONEIOS_GL_SURFACE=copy MESA_SHADER_CACHE_DISABLE=true` for software rendering. Leave `BASELINE` and `K2VIEW_CONTROL` unset for the patched run.

| Source | Test |
| --- | --- |
| [ab.c](tests/ab.c) | Pixel and padding comparison. Set BASELINE=1 only with the pre-43F full-copy control. |
| [damage_test.c](tests/damage_test.c) | Crops, failed locks and surface reuse. Link with `-Wl,--wrap=IOSurfaceLock`. |
| [drawable.c](tests/drawable.c) | Four queued drawable lifetime cases. |
| [preflight.c](tests/preflight.c) | Host harness with the guest surface self-test body substituted into its GL core. |

The Rust tests for the lab build use external fixtures. `FD512_BUNDLE` points to the probe package, `FD512_UI_BUNDLE` to the unsigned UI test package, `FD512_KC` to the current collection and `LINKED_XNU_43C` to the graphics-enabled test Mach-O. These fixtures are deliberately excluded. The local Rust KGSL SVM path is independent of the optional C drm2kgsl renderer.

## What still blocks a live frame

The current 20F66 guest collection lacks both KEY2 GL discovery hooks. A locally relinked test Mach-O exposes both hooks but is an intermediate build. The arm64 driver is unsigned. The host checks the package layout, target, driver markers and signature section. These are compatibility checks. Actual authentication stays with the platform.

With a matching guest collection and a driver accepted by the platform, the lab profile uses `ONEIOS_KEY2_FD_STANDALONE=1` for the probe or `ONEIOS_KEY2_FD_STANDALONE=compositor` for the UI. The latter requires the correct standalone build, eight logical CPUs, KGSL readiness and both guest flags. If prerequisites are absent the new profile keeps the existing graphics arguments.

For a device result, verify the backboardd preflight, then correlate `K2F UI writes=` with successful KGSL completion for the same client and visible frame changes. Report frame intervals and input latency separately. A detected Adreno, a probe submission or a display refresh rate alone cannot establish delivered Home Screen frames.
