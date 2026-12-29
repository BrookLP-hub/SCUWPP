package scuwpp;

import legend.core.GameEngine;
import legend.core.platform.SdlPlatformManager;
import legend.core.platform.Window;
import legend.core.renderer.RenderApi;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.concurrent.atomic.AtomicInteger;

public final class EngineSdlSmoke {
  private static Path result;

  private EngineSdlSmoke() { }

  private static void record(final String text) {
    try {
      Files.writeString(result, text + '\n', StandardOpenOption.CREATE, StandardOpenOption.APPEND);
    } catch(final Throwable t) {
      t.printStackTrace();
    }
    System.err.println(text);
  }

  private static void runPlatform(final SdlPlatformManager manager, final long durationMs) throws InterruptedException {
    final Thread stopper = new Thread(() -> {
      try {
        Thread.sleep(durationMs);
      } catch(final InterruptedException e) {
        Thread.currentThread().interrupt();
      }
      manager.stop();
    });
    stopper.setName("SCUWPP-engine-sdl-stop");
    stopper.start();
    manager.run();
    stopper.join();
  }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    result = localState.resolve("scuwpp-gl-result.txt");
    SdlPlatformManager manager = null;
    boolean platformInitialized = false;

    try {
      record("SCUWPP-ENGINE-SDL-START");
      System.setProperty("scuwpp.headless", "true");
      System.setProperty("log4j.skipJansi", "true");
      System.setProperty("user.dir", localState.toString());
      System.setProperty("scuwpp.logDir", localState.toString());
      System.setProperty("log4j2.configurationFile", "scuwpp-log4j2.xml");
      for(final String directory : new String[] {"isos", "files", "patches", "mods", "saves", "lang"}) {
        Files.createDirectories(localState.resolve(directory));
      }

      GameEngine.start();
      record("SCUWPP-ENGINE-HEADLESS-PASS");

      manager = new SdlPlatformManager();
      manager.init();
      platformInitialized = true;
      record("SCUWPP-REAL-PLATFORM-INIT-PASS");

      final Window window = manager.addWindow("SCUWPP Engine SDL smoke", 1280, 720);
      final RenderApi api = window.getRenderApi();
      api.init();
      record("SCUWPP-REAL-GLAPI-PASS " + api.getClass().getName());

      final AtomicInteger frames = new AtomicInteger();
      window.events().onDraw(() -> {
        api.clearColour(0.20f, 0.60f, 0.80f);
        api.clear(true, true, false);
        frames.incrementAndGet();
      });
      window.show();
      record("SCUWPP-REAL-WINDOW-SHOW-PASS");
      runPlatform(manager, 2000);
      record("SCUWPP-REAL-SDL-FRAMES=" + frames.get());
      record("SCUWPP-REAL-GAMEPAD=" + manager.hasGamepad());
      if(frames.get() == 0) {
        throw new IllegalStateException("Real SdlWindow completed no draw callbacks");
      }

      window.close();
      runPlatform(manager, 100);
      manager.destroy();
      platformInitialized = false;
      manager = null;
      record("SCUWPP-ENGINE-SDL-PASS");
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      record("SCUWPP-ENGINE-SDL-FAIL " + t + '\n' + stack);
      throw new RuntimeException("SCUWPP engine SDL smoke failed", t);
    } finally {
      if(manager != null && platformInitialized) {
        try {
          manager.destroy();
        } catch(final Throwable t) {
          t.printStackTrace();
        }
      }
    }
  }
}
