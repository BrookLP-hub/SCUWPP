# Lessons for future Xbox/UWP porting projects

## Verification and evidence

1. **Attach every result to an exact commit, package version and SHA-256.** Never let an old hardware pass implicitly become a claim about current source.
2. **Use three distinct labels:** `[Inspected]`, `[CI/Linux]`/`[CI/Windows]`, and `[Xbox]`. A successful compile, frame counter, `Present`, `AL_PLAYING`, or automation `ok=true` answers only its own narrow question.
3. **Separate machine evidence from human acceptance.** Pixel readback can support a draw test; visible title/gameplay needs screenshot review or human confirmation. An audio state transition is not proof that a person heard sound.
4. **Change one variable per hardware A/B.** Record the package hash, manifest version, exact first failing marker, unchanged controls and next blocker. Avoid stacks of speculative fixes.
5. **Timebox dead ends and write a verdict.** “Failed on this package/hardware”, “not pursued”, and “unverified” are more useful than an indefinite collection of spikes.

## Debuggability on a headless console

6. **Write logs to writable `LocalState` and optionally stream them over LAN.** Console runs are manual and remote; silent startup failures are expensive.
7. **Flush bounded stage markers around every risky operation.** A last marker such as `draw ok` followed by no `finish ok` localizes a crash better than a single final success flag.
8. **Do not rely on captured Java `System.err`.** The project needed an explicit Log4j file because native stderr redirection did not reliably preserve Java diagnostics on UWP.
9. **Make automation failure classes explicit.** Screenshot RPC failure may be nonfatal while installation, launch, log retrieval, missing result files and absent final markers remain fatal.
10. **Verify installation independently.** An install response can be a false positive; query package registration. Use bounded waits and a FIFO console lock so probes do not overlap.

## UWP, JVM and native lifecycle

11. **Activate first, then start heavy work.** Watchdog-friendly activation and background initialization are separate concerns.
12. **Respect the selected UI framework’s callback lifetime.** In the non-XAML SDL3-UWP path, Java had to run inside the SDL app callback; code placed after `SDL_RunApp` was not a valid handoff.
13. **Use AppContainer-compatible memory and file APIs.** The JVM probe used `VirtualAllocFromApp`/`VirtualProtectFromApp` for W^X and required the `codeGeneration` capability.
14. **Set both process CWD and Java `user.dir` when native and Java libraries disagree.** NIO, `RandomAccessFile` and STB did not all resolve relative runtime paths the same way.
15. **Plan for writable runtime state.** Packaged application directories and `LocalState` have different roles; disc extraction, extracted files, saves and logs belong in writable user-state locations.

## Dependency closure and graphics

16. **Audit the whole dependency closure, not just the top-level DLL.** Store CRT/`_APP` imports, VCLibs, DXIL, mimalloc, Opus, OpenAL and atomic-wait CRT each caused a distinct integration issue.
17. **Pin hashes and inspect binaries.** Verify source/archive hashes, Microsoft Authenticode signatures where applicable, PE imports/exports, and prohibited desktop dependencies such as WINMM in the UWP audio path.
18. **Do not generalize from a clear screen.** Meaningful graphics probes used exact pixel readback, geometry shaders, adjacency primitives, UBOs, integer textures and sRGB. Even then, LogicOp remained a separate unresolved path.
19. **Keep architectural failures distinct.** The earlier WP0 WGL/EGL probe and the later Spike-4 DXIL host were different packages and paths. A later pass is not proof that every earlier failure had the same cause or was fixed.
20. **Preserve the desktop renderer when mod compatibility matters.** Switching to ANGLE/GLES is a renderer/toolchain port, not a drop-in dependency change, especially with geometry shaders and custom transpilation.

## Discs, audio and mods

21. **Keep user game content out of Git and MSIX.** Provision runtime files and disc images into `LocalState`, hash-check provisioning where practical, and scan packages for prohibited content.
22. **Run extraction off the activation/UI thread.** Add start/complete/failure markers, bounded waits and heap/native-memory observations; a 2 GB Java heap does not describe total console commit.
23. **Test each disc layout with real user-supplied input.** Synthetic MODE1/MODE2/ISO/CUE checks do not prove a commercial dump or every CUE variant.
24. **Treat audio API and audible output as separate milestones.** WASAPI selection and PLAYING→STOPPED are useful; human listening, streaming, mixing and suspend/resume are later tests.
25. **Choose static versus dynamic third-party linking deliberately.** The static LGPL probe needs relink objects; the dynamic engine integration ships exact corresponding source and import/export reports.
26. **Do not equate core-mod loading with mod compatibility.** A real mod loader passing its built-in mods is only the first compatibility milestone.

## License, secrets and release hygiene

27. **Check licenses before copying code or binaries.** Keep upstream source/patches and third-party notices with the corresponding distribution. Restrictive reference-only licenses are not candidates for public forks.
28. **Never commit private signing keys.** Inject the PFX and password as secrets, generate only the public CER as a build artifact, and rotate any key that has already appeared in a public ref.
29. **Avoid release factories.** Manual, batched MSIX milestones with `publish_release=false` by default are easier to review than dozens of automatic draft/versioned releases.
30. **Choose the project’s own license explicitly.** Third-party notices do not substitute for a root license covering original host code.
