# Autoloop console run — spike1-0d1a18c

Physical Xbox Series S Dev Mode, package `0.1.37.0`, 2026-12-29.

Source on Homedroid: `XboxLogs/2026-12-29T03-28-00-195Z`.

- The autoloop installed the release, launched the app, and retrieved fresh logs without manual intervention.
- W^X/JIT and all six synthetic disc-image checks passed.
- D3D presented 4779 frames; one gamepad was `CONNECTED`. Neither visual output nor an input change was verified.
- The native log confirms that `-Djava.home` used the extended-length `\\?\` prefix.
- The engine still failed in `WindowsLinkSupport.getRealPath()` while loading `jre\conf\security\java.security`. The exception path was normalized back to the ordinary `S:\Program Files\WindowsApps\...` form.
- Conclusion: the extended-length path does not fix JDK-8352728. This experiment was reverted; no further path/copy shim will be built on it.

The next build instead pins Corretto `25.0.5.1.2`, whose inspected `Security.java` contains the upstream JDK-8352728 fix and no `toRealPath()` call in `SecPropLoader.loadFromPath()`.

These are physical-hardware results, not Linux or CI claims.
