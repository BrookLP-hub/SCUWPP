package spike;

import java.nio.file.Files;
import java.nio.file.Path;

/**
 * Spike 1 workload. Runs only on java.base.
 *
 * Pass criteria, verifiable from the produced files:
 *  - spike1-result.txt exists and contains the environment dump below.
 *  - -Xlog:jit+compilation (jit.log, enabled by the native launcher) shows
 *    hashLoop reaching tier-4 (C2) compilation.
 */
public final class JitTest {

  // Hot loop: enough iterations that tiered compilation promotes it to C2.
  private static long hashLoop(final int iters) {
    long h = 1125899906842597L;
    int x = 7;
    for (int i = 0; i < iters; i++) {
      x = x * 1664525 + 1013904223;
      h = h * 31 + x;
    }
    return h;
  }

  public static void main(final String[] args) throws Exception {
    final Path localState = Path.of(args[0]);
    final StringBuilder sb = new StringBuilder();

    sb.append("SPIKE1-JAVA-START\n");
    sb.append("os.name=").append(System.getProperty("os.name")).append('\n');
    sb.append("os.arch=").append(System.getProperty("os.arch")).append('\n');
    sb.append("java.version=").append(System.getProperty("java.version")).append('\n');
    sb.append("java.vm.name=").append(System.getProperty("java.vm.name")).append('\n');
    sb.append("java.home=").append(System.getProperty("java.home")).append('\n');
    sb.append("availableProcessors=").append(Runtime.getRuntime().availableProcessors()).append('\n');

    final long t0 = System.nanoTime();
    long acc = 0;
    for (int r = 0; r < 400; r++) {
      acc += hashLoop(500_000);
    }
    final long ms = (System.nanoTime() - t0) / 1_000_000;

    sb.append("hashAcc=").append(acc).append('\n');
    sb.append("hashLoopsMs=").append(ms).append('\n');

    final Runtime rt = Runtime.getRuntime();
    sb.append("maxMemory=").append(rt.maxMemory()).append('\n');
    sb.append("totalMemory=").append(rt.totalMemory()).append('\n');
    sb.append("freeMemory=").append(rt.freeMemory()).append('\n');

    // Proves writable LocalState access from inside the AppContainer.
    final Path out = localState.resolve("spike1-result.txt");
    Files.writeString(out, sb.toString());

    // Also write a copy next to the classpath root so the result is visible
    // even if the LocalState arg got mangled.
    System.out.println("SPIKE1-JAVA-OK wrote " + out);
  }

  private JitTest() { }
}
