package scuwpp;

import legend.core.GameEngine;
import legend.core.audio.AudioThread;
import legend.core.platform.SdlPlatformManager;
import legend.core.platform.Window;
import legend.core.renderer.RenderApi;
import legend.game.EngineStates;
import legend.game.modding.coremod.CoreEngineStateTypes;
import legend.game.unpacker.Unpacker;
import org.lwjgl.BufferUtils;
import org.lwjgl.opengl.GL11C;
import org.lwjgl.util.opus.Opus;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.ByteBuffer;
import java.nio.ShortBuffer;
import java.nio.file.DirectoryStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;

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

  private static final String[] REQUIRED_BOOT_FILES = {
    "gfx/ui/ui.png",
    "gfx/ui/logo.png",
    "gfx/ui/title_menu.png",
    "gfx/textures/loading.png",
    "gfx/textures/noslop.png",
    "gfx/textures/icon.png",
    "gfx/intro.mp4",
    "lang/unpacker.en.lang",
    "patches/scripts.csv",
    "patches/libs/widescreen.txt",
  };

  private static Path result;

  private EngineSdlSmoke() { }

  private static synchronized void record(final String text) {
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

  private static void verifyOpus() {
    final long encoder = Opus.opus_encoder_create(48_000, 1, Opus.OPUS_APPLICATION_AUDIO, null);
    if(encoder == 0) {
      throw new IllegalStateException("Opus encoder creation failed");
    }

    try {
      final ShortBuffer input = BufferUtils.createShortBuffer(960);
      final ByteBuffer output = BufferUtils.createByteBuffer(500);
      final int encoded = Opus.opus_encode(encoder, input, 960, output);
      if(encoded <= 0) {
        throw new IllegalStateException("Opus encode failed: " + encoded);
      }
      record("SCUWPP-BOOT-OPUS-PASS version=" + Opus.opus_get_version_string() + " encoded=" + encoded);
    } finally {
      Opus.opus_encoder_destroy(encoder);
    }
  }

  private static void verifyOpenal() {
    final List<String> devices = AudioThread.getDevices();
    record("SCUWPP-BOOT-OPENAL-ENUM-PASS devices=" + devices.size() + " names=" + devices);
  }

  private static long readBootTimeout(final Path localState, final long defaultValue) {
    try {
      final Path file = localState.resolve("scuwpp-boot-timeout-ms.txt");
      if(Files.exists(file)) {
        final long value = Long.parseLong(Files.readString(file).trim());
        if(value < 0 || value > 3_600_000) {
          throw new IllegalArgumentException("Boot timeout outside 0..3600000 ms: " + value);
        }
        return value;
      }
    } catch(final Throwable t) {
      record("SCUWPP-BOOT-TIMEOUT-FAIL " + t);
    }
    return defaultValue;
  }

  private static long readAudioListenMs(final Path localState) {
    try {
      final Path file = localState.resolve("scuwpp-audio-listen-ms.txt");
      if(Files.exists(file)) {
        final long value = Long.parseLong(Files.readString(file).trim());
        if(value < 0 || value > 120_000) {
          throw new IllegalArgumentException("Audio listen window outside 0..120000 ms: " + value);
        }
        return value;
      }
    } catch(final Throwable t) {
      record("SCUWPP-BOOT-AUDIO-LISTEN-FAIL " + t);
    }
    return 60_000;
  }

  private static void runBootProbe(final Path localState) {
    try {
      record("SCUWPP-BOOT-START");
      System.setProperty("scuwpp.headless", "false");
      System.setProperty("scuwpp.bootProbe", "true");
      final boolean audioEnabled = !Files.exists(localState.resolve("scuwpp-audio-disabled.txt"));
      System.setProperty("scuwpp.bootAudio", Boolean.toString(audioEnabled));
      System.setProperty("scuwpp.audioDisabled", Boolean.toString(!audioEnabled));
      record("SCUWPP-BOOT-AUDIO-MODE=" + (audioEnabled ? "enabled" : "disabled"));
      System.setProperty("log4j.skipJansi", "true");
      System.setProperty("user.dir", localState.toString());
      System.setProperty("scuwpp.logDir", localState.toString());
      System.setProperty("log4j2.configurationFile", "scuwpp-log4j2.xml");
      for(final String directory : new String[] {"isos", "files", "patches", "mods", "saves", "lang"}) {
        Files.createDirectories(localState.resolve(directory));
      }

      record("SCUWPP-PATH-CWD " + Path.of("").toAbsolutePath());
      record("SCUWPP-PATH-ISOS " + Path.of("isos").toAbsolutePath());
      record("SCUWPP-PATH-LOCALSTATE " + localState);

      int missing = 0;
      int total = 0;
      for(final String[] files : new String[][] {REQUIRED_RUNTIME_FILES, REQUIRED_BOOT_FILES}) {
        for(final String file : files) {
          total++;
          final Path path = Path.of(file);
          final boolean exists = Files.isRegularFile(path);
          if(!exists) {
            missing++;
          }
          record("SCUWPP-BOOT-ASSET " + (exists ? "EXISTS " : "MISSING ") + file + " -> " + path.toAbsolutePath());
        }
      }
      record("SCUWPP-BOOT-ASSET-SCAN missing=" + missing + " total=" + total);
      if(missing != 0) {
        throw new IllegalStateException("Boot runtime is incomplete: missing=" + missing + " total=" + total);
      }

      int discCount = 0;
      try(final DirectoryStream<Path> discs = Files.newDirectoryStream(localState.resolve("isos"))) {
        for(final Path disc : discs) {
          if(Files.isRegularFile(disc)) {
            discCount++;
            record("SCUWPP-BOOT-DISC " + disc.getFileName() + " bytes=" + Files.size(disc));
          }
        }
      }
      record("SCUWPP-BOOT-DISC-COUNT=" + discCount);
      if(discCount == 0) {
        throw new IllegalStateException("No user disc images found in LocalState\\isos");
      }

      final int bootDiscCount = discCount;
      if(audioEnabled) {
        verifyOpenal();
      }
      verifyOpus();

      final long audioListenMs = audioEnabled ? readAudioListenMs(localState) : 0;
      final AtomicLong audioListenStart = new AtomicLong(-1);
      final AtomicBoolean bootPassRecorded = new AtomicBoolean();
      record("SCUWPP-BOOT-AUDIO-LISTEN-MS=" + audioListenMs);
      final AtomicInteger frames = new AtomicInteger();
      final AtomicInteger titleFrames = new AtomicInteger();
      final AtomicBoolean titleStateLogged = new AtomicBoolean();
      GameEngine.BOOT_TITLE_READY = false;
      GameEngine.BOOT_STAGE = EngineSdlSmoke::record;
      GameEngine.BOOT_FRAME = () -> {
        final int count = frames.incrementAndGet();
        if(count == 1) {
          record("SCUWPP-BOOT-FIRST-FRAME");
        }
        if(count % 120 == 0) {
          final Runtime runtime = Runtime.getRuntime();
          record("SCUWPP-BOOT-MEMORY frames=" + count + " used=" + (runtime.totalMemory() - runtime.freeMemory()) + " total=" + runtime.totalMemory() + " max=" + runtime.maxMemory());
        }
        if(EngineStates.currentEngineState_8004dd04 != null && EngineStates.currentEngineState_8004dd04.is(CoreEngineStateTypes.TITLE.get()) && titleStateLogged.compareAndSet(false, true)) {
          record("SCUWPP-BOOT-TITLE-STATE " + EngineStates.currentEngineState_8004dd04.getClass().getName());
        }
        if(!GameEngine.BOOT_TITLE_READY) {
          return;
        }

        final int titleCount = titleFrames.incrementAndGet();
        if(titleCount == 1 || titleCount == 30) {
          try {
            final int width = GameEngine.RENDERER.window().getWidth();
            final int height = GameEngine.RENDERER.window().getHeight();
            final ByteBuffer pixel = BufferUtils.createByteBuffer(4);
            GL11C.glReadPixels(width / 2, height / 2, 1, 1, GL11C.GL_RGBA, GL11C.GL_UNSIGNED_BYTE, pixel);
            record("SCUWPP-BOOT-TITLE-READBACK frame=" + titleCount + " pixel=" + (pixel.get(0) & 0xff) + "," + (pixel.get(1) & 0xff) + "," + (pixel.get(2) & 0xff) + "," + (pixel.get(3) & 0xff) + " glError=" + GL11C.glGetError());
          } catch(final Throwable t) {
            record("SCUWPP-BOOT-TITLE-READBACK-FAIL " + t);
          }
        }
        if(titleCount == 120) {
          record("SCUWPP-BOOT-TITLE-FRAMES=120");
        }
        if(titleCount >= 120 && !bootPassRecorded.get()) {
          if(audioListenMs > 0) {
            final long started = audioListenStart.get();
            if(started < 0) {
              if(audioListenStart.compareAndSet(-1, System.nanoTime())) {
                record("SCUWPP-BOOT-AUDIO-LISTEN-BEGIN ms=" + audioListenMs);
              }
              return;
            }
            final long elapsedMs = (System.nanoTime() - started) / 1_000_000;
            if(elapsedMs < audioListenMs) {
              return;
            }
            record("SCUWPP-BOOT-AUDIO-LISTEN-END elapsedMs=" + elapsedMs);
          }
          if(bootPassRecorded.compareAndSet(false, true)) {
            record("SCUWPP-BOOT-PASS discs=" + bootDiscCount + " frames=" + frames.get() + " titleFrames=" + titleCount);
          }
        }
      };

      final long timeoutMs = readBootTimeout(localState, discCount < 4 ? 20_000 : 0);
      Thread stopper = null;
      if(timeoutMs > 0) {
        stopper = new Thread(() -> {
          try {
            Thread.sleep(timeoutMs);
            record("SCUWPP-BOOT-STOP timeoutMs=" + timeoutMs + " frames=" + frames.get() + " titleFrames=" + titleFrames.get());
            Unpacker.stop();
            GameEngine.PLATFORM.stop();
          } catch(final InterruptedException e) {
            Thread.currentThread().interrupt();
          }
        });
        stopper.setName("SCUWPP-boot-stop");
        stopper.setDaemon(true);
        stopper.start();
      }

      try {
        GameEngine.start();
      } finally {
        if(stopper != null) {
          stopper.interrupt();
        }
      }

      record("SCUWPP-BOOT-FRAMES-TOTAL=" + frames.get() + " titleFrames=" + titleFrames.get());
      if(titleFrames.get() < 120) {
        throw new IllegalStateException("Boot ended before 120 ready title frames: frames=" + frames.get() + " titleFrames=" + titleFrames.get());
      }
      if(!bootPassRecorded.get()) {
        throw new IllegalStateException("Boot ended before BOOT-PASS/audio listen completion: frames=" + frames.get() + " titleFrames=" + titleFrames.get());
      }
      record("SCUWPP-BOOT-COMPLETE discs=" + discCount + " frames=" + frames.get() + " titleFrames=" + titleFrames.get());
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      record("SCUWPP-ENGINE-FAIL SCUWPP-BOOT-FAIL " + t + '\n' + stack);
      throw new RuntimeException("SCUWPP boot probe failed", t);
    }
  }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    result = localState.resolve("scuwpp-gl-result.txt");
    final String mode = readProbeMode(localState);
    record("SCUWPP-PROBE-MODE=" + mode);
    if("sdl".equals(mode)) {
      runLegacySdlSmoke(localState);
    } else if("boot".equals(mode)) {
      runBootProbe(localState);
    } else {
      runRendererProbe(localState);
    }
  }
}
