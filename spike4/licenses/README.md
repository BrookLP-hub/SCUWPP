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

CI downloads the pinned binary artifacts and verifies these hashes before
packaging. The DLLs themselves are not committed to this repository.
