package scuwpp;

import org.lwjgl.opengl.GL;
import org.lwjgl.opengl.GLCapabilities;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;

import static org.lwjgl.opengl.GL11.GL_COLOR_BUFFER_BIT;
import static org.lwjgl.opengl.GL11.GL_RENDERER;
import static org.lwjgl.opengl.GL11.GL_VENDOR;
import static org.lwjgl.opengl.GL11.GL_VERSION;
import static org.lwjgl.opengl.GL11.glClear;
import static org.lwjgl.opengl.GL11.glClearColor;
import static org.lwjgl.opengl.GL11.glGetString;
import static org.lwjgl.sdl.SDLError.SDL_GetError;
import static org.lwjgl.sdl.SDLInit.SDL_INIT_GAMEPAD;
import static org.lwjgl.sdl.SDLInit.SDL_INIT_VIDEO;
import static org.lwjgl.sdl.SDLInit.SDL_Quit;
import static org.lwjgl.sdl.SDLInit.SDL_Init;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_CONTEXT_MAJOR_VERSION;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_CONTEXT_MINOR_VERSION;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_CONTEXT_PROFILE_CORE;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_CONTEXT_PROFILE_MASK;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_CreateContext;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_DestroyContext;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_MakeCurrent;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_SetAttribute;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_SetSwapInterval;
import static org.lwjgl.sdl.SDLVideo.SDL_GL_SwapWindow;
import static org.lwjgl.sdl.SDLVideo.SDL_CreateWindow;
import static org.lwjgl.sdl.SDLVideo.SDL_DestroyWindow;
import static org.lwjgl.sdl.SDLVideo.SDL_ShowWindow;
import static org.lwjgl.sdl.SDLVideo.SDL_WINDOW_HIDDEN;
import static org.lwjgl.sdl.SDLVideo.SDL_WINDOW_OPENGL;

public final class SdlSmoke {
  private static Path result;

  private SdlSmoke() { }

  private static void record(final String text) {
    try {
      Files.writeString(result, text + '\n', StandardOpenOption.CREATE, StandardOpenOption.APPEND);
    } catch(final Throwable t) {
      t.printStackTrace();
    }
    System.err.println(text);
  }

  private static void check(final boolean condition, final String action) {
    if(!condition) {
      throw new IllegalStateException(action + ": " + SDL_GetError());
    }
  }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    result = localState.resolve("scuwpp-gl-result.txt");
    long window = 0;
    long context = 0;
    boolean sdlReady = false;

    try {
      record("SCUWPP-SDL-JAVA-START");
      record("JAVA_LIBRARY_PATH=" + System.getProperty("java.library.path"));
      record("LWJGL_LIBRARY_PATH=" + System.getProperty("org.lwjgl.librarypath"));

      check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD), "SDL_Init");
      sdlReady = true;
      record("SDL_INIT=PASS");
      check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3), "SDL_GL_SetAttribute major");
      check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3), "SDL_GL_SetAttribute minor");
      check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE), "SDL_GL_SetAttribute profile");

      window = SDL_CreateWindow("SCUWPP LWJGL SDL smoke", 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
      check(window != 0, "SDL_CreateWindow");
      record("WINDOW=PASS");
      context = SDL_GL_CreateContext(window);
      check(context != 0, "SDL_GL_CreateContext");
      check(SDL_GL_MakeCurrent(window, context), "SDL_GL_MakeCurrent");
      record("GL_CONTEXT=PASS");
      check(SDL_GL_SetSwapInterval(0), "SDL_GL_SetSwapInterval");

      final GLCapabilities capabilities = GL.createCapabilities();
      record("GL_CAPABILITIES=PASS OpenGL33=" + capabilities.OpenGL33);
      check(capabilities.OpenGL33, "OpenGL 3.3 Core capabilities");
      record("GL_VENDOR=" + glGetString(GL_VENDOR));
      record("GL_RENDERER=" + glGetString(GL_RENDERER));
      record("GL_VERSION=" + glGetString(GL_VERSION));
      check(SDL_ShowWindow(window), "SDL_ShowWindow");

      for(int frame = 0; frame < 60; frame++) {
        glClearColor(0.20f, 0.60f, 0.80f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        check(SDL_GL_SwapWindow(window), "SDL_GL_SwapWindow frame " + frame);
      }
      record("SWAP_FRAMES=60");
      record("SCUWPP-SDL-JAVA-PASS");
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      record("SCUWPP-SDL-JAVA-FAIL " + t + '\n' + stack);
      throw new RuntimeException("SCUWPP SDL smoke failed", t);
    } finally {
      if(context != 0) SDL_GL_DestroyContext(context);
      if(window != 0) SDL_DestroyWindow(window);
      if(sdlReady) SDL_Quit();
    }
  }
}
