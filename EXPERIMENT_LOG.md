# SCUWPP Experiment Log

Hypothesis → change → evidence → verdict. Three-strike rule: after 3 failed
attempts on one bug, stop patching and write a minimal repro or switch strategy.

Verification labels: (1) inspected in repo, (2) built/tested on Linux CI,
(3) verified on physical Xbox Series S Dev Mode hardware.

## Spike 1: UWP shell + log sidecar + embedded Corretto 25 JIT

### Attempt 1: Windows MSVC runner (commits c6b8d57, f5fb3ee)
- **Hypothesis:** GitHub Actions `windows-latest` runner can build the MSIX
  with MSVC + makeappx + signtool.
- **Change:** Initial `spike1-build.yml` on `windows-latest`.
- **Evidence:** CI failed — PowerShell 5.1 `Expand-Archive` overload bug on the
  Corretto zip (f5fb3ee fixed with `tar.exe`).
- **Verdict:** Abandoned. No Windows PC locally means no local debugging of
  Windows-specific failures; each CI round-trip is slow.

### Attempt 2: Linux cross-build with wine32:i386 (commit 221a589)
- **Hypothesis:** `uwp-crossbuild` (clang-cl + Windows SDK under Wine) on
  `ubuntu-latest` avoids the Windows runner entirely.
- **Change:** Switched to `ubuntu-latest` + `setup-toolchain.sh` installing
  `wine wine32:i386` + multiarch.
- **Evidence:** CI failed at `fetch-sdk.sh` — `sdksetup.exe /layout` died with
  exit 120. Log showed `wine: created the configuration directory
  '/home/runner/.wine32'` — Ubuntu's wine wrapper routed the 32-bit installer
  into a separate `~/.wine32` prefix where the layout download failed.
- **Verdict:** wine32:i386 + multiarch is wrong for this toolchain.

### Attempt 3: Wine 10 new-WoW64, no wine32 (commit e223e5e)
- **Hypothesis:** Wine 10's new-WoW64 mode runs 32-bit SDK tools inside the
  single `~/.wine` prefix. Match uwp-crossbuild's own CI (which installs only
  `wine wine64 winetricks`).
- **Change:** Removed `wine32:i386` and `dpkg --add-architecture i386`.
- **Evidence:** CI still failed at `fetch-sdk.sh` — same exit 120, same
  `setupapi:do_file_copyW Unsupported style(s) 0x10`. Log now showed the
  single `~/.wine` prefix and `experimental wow64 mode`, so the prefix issue
  was fixed but the SDK web installer still cannot run under Ubuntu 26.04's
  Wine 10.0 repack (`10.0~repack-12ubuntu1`).
- **Verdict:** Wine 10.0's setupapi cannot run `sdksetup.exe /layout`.
  Need a different Wine version.

### Attempt 4: Pin Wine 11.14 from WineHQ + pre-built xwin + /MT (commits c31deea, 0250b3b)
- **Hypothesis:** Wine 11.14 (the version uwp-crossbuild verifies against)
  fixes the setupapi failure. WineHQ publishes `resolute` (Ubuntu 26.04)
  builds. Also fix two latent issues found by code inspection:
  (a) `cargo install xwin` takes 2m17s — use the pre-built 0.9.0 binary like
      uwp-crossbuild's own CI does;
  (b) without `/MT` the link defaults to `/MD` and the PE imports desktop
      MSVCP140.dll/VCRUNTIME140.dll, which pe-import-audit rejects
      (uwp-crossbuild gotcha n°19, 0x80270300 observed on Xbox).
- **Change:** `setup-toolchain.sh` adds WineHQ repo, pins
  `wine-devel=11.14~resolute-1`, uses pre-built xwin, adds
  `fetch-cppwinrt-native.sh`. `build-linux.sh` passes `/MT` through to
  clang-cl. Workflow adds `concurrency` cancel-in-progress and optional
  `SCUWPP_PFX` secret decode.
- **Evidence:** First push (c31deea) failed in 29s — WineHQ key URL was wrong
  (`https://dl.winehq.org/winehq.key` → 404; correct:
  `https://dl.winehq.org/wine-builds/winehq.key`) and `wine-devel-amd64` is
  not a separate package on resolute (it is a single `wine-devel` package).
  Fixed in 0250b3b.
- **Verdict:** CI running at time of writing. Result pending.

### Attempt 5: Native Windows CI (commits 44d87a3 through 8f9d480) — BUILD SUCCESS
- **Hypothesis:** GitHub Actions `windows-latest` provides MSVC + Windows SDK
  preinstalled. Native `cl.exe`/`link.exe`/`midlrt`/`cppwinrt`/`makeappx`/
  `signtool` eliminates the entire Wine toolchain problem.
- **Change:** New `spike1/scripts/build-windows.ps1` drives the native
  toolchain. Workflow switched to `runs-on: windows-latest` with
  `ilammy/msvc-dev-cmd@v1`. Old Linux scripts removed.
- **Evidence — iterative fixes, each read from the actual CI error:**
  1. **Double CI runs:** every push triggered both `push` and
     `pull_request` events (PR #1 open). Concurrency group used
     `github.ref` which differs per event type, so cancel-in-progress
     never fired. Fixed: dropped `pull_request` trigger, grouped on
     `github.head_ref || github.ref_name`.
  2. **cppwinrt produced no `App.g.h`:** debug output revealed cppwinrt
     was working all along — it generated `scuwpp.App.g.h`
     (fully-qualified name), not `App.g.h`. Fixed the script check and
     the `#include` in `App.h`.
  3. **NuGet cppwinrt version mismatch:** SDK 10.0.26100 headers report
     `CPPWINRT_VERSION 2.0.250303.5`, which does not exist on NuGet
     (closest: 2.0.250303.1 → BlobNotFound). Reverted to the SDK's own
     cppwinrt.exe, which matches its headers exactly.
  4. **`CreateFileW` not declared:** desktop-only API. Under
     `WINAPI_FAMILY_APP`, replaced with `CreateFile2`.
  5. **`VirtualFreeFromApp` not declared:** does not exist. Only
     `VirtualAllocFromApp`/`VirtualProtectFromApp` have "FromApp"
     variants; freeing uses regular `VirtualFree`.
  6. **`module.g.cpp` cannot find `scuwpp.App.h`:** the generated factory
     includes the implementation header by its fully-qualified name.
     Added a forwarding header `scuwpp.App.h` → `App.h`.
- **Verdict:** **CI build SUCCESS** (run 52410019939, commit 8f9d480).
  MSIX (143,639,343 bytes) + SCUWPP-dev.cer attached to draft Release
  `spike1`. Status: **(2) built on Windows CI, NOT console-verified.**
  Ready for sideload testing on physical Xbox Series S Dev Mode.

### Known latent risks (inspected in repo, not yet hit in CI)

- **Store CRT vs static CRT:** `/MT` chosen over `--store-crt` because static
  CRT needs no `Microsoft.VCLibs` framework dependency on the console
  (uwp-crossbuild n°19/n°20). If `/MT` produces its own import-audit
  failures, the fallback is `fetch-vclibs.sh` + `--store-crt` + manifest
  `PackageDependency`.
- **`.pfx` committed to repo:** `certs/SCUWPP-dev.pfx` is a throwaway
  self-signed dev cert (password "dev") but should move to the `SCUWPP_PFX`
  Actions secret. The session's `gh` token lacks `secrets` scope — the user
  must add it via repo Settings > Secrets > Actions. Workflow currently falls
  back to the committed .pfx with a warning.
- **Wine 11.14 amd64-only on resolute:** no i386 packages published. 32-bit
  SDK tools (midlrt.exe is x64, makepri.exe has both) run via new-WoW64.
  `fetch-cppwinrt-native.sh` removes the cppwinrt.exe PE32 dependency
  entirely.
- **makepri under Wine:** uwp-crossbuild issue #11 reports makepri broken on
  Wine 11.15+; 11.14 should be OK. resources.pri is optional for install
  anyway (uwp-crossbuild README "Known limits").
- **ws2_32 import:** the TCP-9001 log listener links `ws2_32.lib`. Not on
  pe-import-audit's forbidden list; `privateNetworkClientServer` capability
  covers it. Untested on console.
