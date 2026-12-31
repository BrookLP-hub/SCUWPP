# OpenAL Soft notices and corresponding source

OpenAL Soft is pinned to commit `f27113ef16e91bb384e0bd68b1ff87717f85b334`, including the Xbox `__wargv` guard from `c14554f4afaadf6e551026297c1905d9aa3ae3fd`. The source archive SHA-256 is `7c3eec8ab7c18b7b5c02dc33f3ec7dedd86fc491b66b6ca1fcdf3822636fe0b3`.

`COPYING.txt` is the GNU LGPLv2 license. The remaining files are the accompanying Apache-2.0, BSD-3-Clause, fmt, GSL and PFFFT notices from the same pinned source archive.

Every Spike-4 Windows release that contains the dynamically linked UWP `OpenAL.dll` also attaches `openal-soft-source.tar.gz`, the exact corresponding source archive, and `openal-dll-inspection.txt`, its import/export inspection. Dynamic linking is used instead of the static Spike-5 probe; no static relink object package is claimed for this DLL.

[Inspected] LWJGL 3.4.3's stock Windows x64 native JAR has SHA-256 `2d48d9ab49badd70a2af9a5299f7b337f4813def20d4216f456a8b49dbe00824`. Its single `OpenAL.dll` exports the AL/ALC functions used by LWJGL's `SharedLibrary`/`GetProcAddress` path, but imports desktop `WINMM.dll`, `USER32.dll` and `SHELL32.dll`. That stock binary is not packaged for UWP. The Spike-4 build instead compiles the pinned source as a dynamic WindowsStore/WASAPI library, checks for dynamic CRT imports and required AL/ALC exports, rejects `WINMM.dll`, and packages the result under the name LWJGL requests: `OpenAL.dll`.
