# Third-party notices

- `SDL3/LICENSE.txt` comes from XboxEmulationHub/SDL3-UWP release
  `release-uwp-3.4.22-1`, asset `SDL-UWP.zip`, SHA-256
  `f4c22b3c091b71aebe07812bb14f520305b01ab4ea351ece35859b798df60743`.
- `Mesa/` contains the license inventory and license texts from
  XboxEmulationHub/mesa-uwp commit `f7979bc051a6620167a6034cb279bac28aeadcb7`,
  matching release `26.3.1`, asset `26.3.1.zip`, SHA-256
  `fa21af753668225f1d7c6f180e51f3f1066a5bf01a5a8bb9e6f97e9186d2b083`.

- `DXIL/LICENSE.txt` is the Microsoft DirectX Shader Compiler license from
  `worleydl/uwp-dep` commit `0ec87d2406b47743772e2787654275a6f6c0e284`.
  The pinned `dxil.dll` has SHA-256
  `0daf173c97c81641632976de55ff6a7a5259799f34a2bc46edc9d71386f38053`;
  CI also verifies its Microsoft Authenticode signature.

- `LWJGL/LICENSE.md` is the BSD-3-Clause license from LWJGL tag `3.4.3`,
  SHA-256 `4c2f770897d0cfda4d9a65bb4d6d6983dccfd57d4c7eb74ea5ded0762cbc0e75`.
  CI verifies the Java JARs and the `lwjgl.dll` / `lwjgl_opengl.dll` native
  JARs against their pinned SHA-256 hashes. The stock Maven `SDL3.dll` is not
  used; the package retains the SDL3-UWP binary above.
- `Corretto/` and `Corretto/legal/` are copied at build time from the pinned
  Corretto `25.0.5.1.2` Windows x64 archive, SHA-256
  `7536e55e8cd5f43ad2f91ece72255afb55cd1d467406c3019c49f518675ce24f`.
  This includes its GPLv2 license, Classpath exception, additional license
  information, and module legal notices.

CI downloads the pinned binary artifacts and verifies these hashes before
packaging. The DLLs themselves are not committed to this repository.
