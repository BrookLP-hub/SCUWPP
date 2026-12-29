package scuwpp;

import legend.core.GameEngine;
import legend.core.platform.SdlPlatformManager;
import legend.core.platform.Window;
import legend.core.renderer.RenderApi;
import org.lwjgl.BufferUtils;
import org.lwjgl.opengl.GL11C;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.ByteBuffer;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

public final class EngineSdlSmoke {
  private static final String[] REQUIRED_RUNTIME_FILES = {
    "gfx/fonts/default.json",
    "gfx/fonts/default.png",
    "gfx/shaders/simple.vsh",
    "gfx/shaders/simple.fsh",
    "gfx/shaders/copy.vsh",
    "gfx/shaders/copy.fsh",
    "gfx/shaders/post.vsh",
    "gfx/shaders/screen.fsh",
    "gfx/shaders/standard.vsh",
    "gfx/shaders/standard.fsh",
    "gfx/shaders/tmd.vsh",
    "gfx/shaders/tmd.gsh",
    "gfx/shaders/tmd.fsh",
    "gfx/shaders/battle_tmd.vsh",
    "gfx/shaders/battle_tmd.fsh",
  };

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

  private static String readProbeMode(final Path localState) {
    try {
      final Path file = localState.resolve("scuwpp-probe-mode.txt");
      if(Files.exists(file)) {
        final String mode = Files.readString(file).trim().toLowerCase();
        if(!mode.isEmpty()) {
          return mode;
        }
      }
    } catch(final Throwable t) {
      t.printStackTrace();
    }
    return "render";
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

  private static void runLegacySdlSmoke(final Path localState) {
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

  private static void runRendererProbe(final Path localState) {
    try {
      record("SCUWPP-RENDER-START");
      System.setProperty("scuwpp.headless", "false");
      System.setProperty("log4j.skipJansi", "true");
      System.setProperty("user.dir", localState.toString());
      System.setProperty("scuwpp.logDir", localState.toString());
      System.setProperty("log4j2.configurationFile", "scuwpp-log4j2.xml");
      for(final String directory : new String[] {"isos", "files", "patches", "mods", "saves", "lang"}) {
        Files.createDirectories(localState.resolve(directory));
      }

      record("SCUWPP-PATH-CWD " + Path.of("").toAbsolutePath());
      record("SCUWPP-PATH-DOT " + Path.of(".").toAbsolutePath().normalize());
      record("SCUWPP-PATH-FONT " + Path.of("gfx/fonts/default.json").toAbsolutePath());
      record("SCUWPP-PATH-ISOS " + Path.of("isos").toAbsolutePath());
      record("SCUWPP-PATH-LOCALSTATE " + localState);

      int missing = 0;
      for(final String file : REQUIRED_RUNTIME_FILES) {
        final Path path = Path.of(file);
        final boolean exists = Files.exists(path);
        if(!exists) {
          missing++;
        }
        record("SCUWPP-ASSET " + (exists ? "EXISTS " : "MISSING ") + file + " -> " + path.toAbsolutePath());
      }
      record("SCUWPP-ASSET-SCAN missing=" + missing + " total=" + REQUIRED_RUNTIME_FILES.length);

      final AtomicInteger frames = new AtomicInteger();
      final AtomicBoolean firstFrame = new AtomicBoolean();
      final AtomicBoolean readbackDone = new AtomicBoolean();

      final Runnable frameCallback = () -> {
        final int count = frames.incrementAndGet();
        if(firstFrame.compareAndSet(false, true)) {
          record("SCUWPP-RENDER-FIRST-FRAME-CALLBACK");
        }
        if(count % 120 == 0) {
          record("SCUWPP-RENDER-FRAMES=" + count);
        }
      };

      final Runnable afterInit = () -> {
        record("SCUWPP-RENDER-INIT-PASS");
        GameEngine.RENDERER.updateResolution();
        GameEngine.RENDERER.window().events().onDraw(() -> {
          if(readbackDone.compareAndSet(false, true)) {
            try {
              record("SCUWPP-RENDER-WINDOW " + GameEngine.RENDERER.window().getWidth() + "x" + GameEngine.RENDERER.window().getHeight());
              GameEngine.RENDERER.updateResolution();
              final ByteBuffer pixel = BufferUtils.createByteBuffer(4);
              GL11C.glReadPixels(0, 0, 1, 1, GL11C.GL_RGBA, GL11C.GL_UNSIGNED_BYTE, pixel);
              record("SCUWPP-RENDER-READBACK pixel=" + (pixel.get(0) & 0xff) + "," + (pixel.get(1) & 0xff) + "," + (pixel.get(2) & 0xff) + "," + (pixel.get(3) & 0xff) + " glError=" + GL11C.glGetError());
            } catch(final Throwable t) {
              record("SCUWPP-RENDER-READBACK-FAIL " + t);
            }
          }
        });
        record("SCUWPP-RENDER-READBACK-REGISTERED");
      };

      GameEngine.startRendererProbe(EngineSdlSmoke::record, frameCallback, afterInit);
      record("SCUWPP-RENDER-FRAMES-TOTAL=" + frames.get());
      if(frames.get() == 0) {
        throw new IllegalStateException("Renderer probe completed no frames");
      }
      record("SCUWPP-RENDER-PASS");
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      record("SCUWPP-RENDER-FAIL " + t + '\n' + stack);
      throw new RuntimeException("SCUWPP renderer probe failed", t);
    }
  }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    result = localState.resolve("scuwpp-gl-result.txt");
    final String mode = readProbeMode(localState);
    record("SCUWPP-PROBE-MODE=" + mode);
    if("sdl".equals(mode)) {
      runLegacySdlSmoke(localState);
    } else {
      runRendererProbe(localState);
    }
  }
}
