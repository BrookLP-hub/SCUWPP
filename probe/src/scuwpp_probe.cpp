// SCUWPP native graphics probe (WP1). No JVM, no game files.
// SDL3-UWP 3.4.22-1 + Mesa-UWP 26.3.1. Entry: SDL3 callback app (SDL_RunApp).
// One variable per run: default WGL/OpenGL 3.3 core; EGL/GLES 3.2 only when the
// automation sets SCUWPP_PROBE_PATH=egl and SDL_VIDEO_FORCE_EGL=1.

#include <SDL3/SDL.h>
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <cstddef>

// ---------- minimal GL types/constants ----------
typedef unsigned int  GLenum, GLuint, GLbitfield;
typedef int  GLint, GLsizei;
typedef char GLchar;
typedef unsigned char GLboolean, GLubyte;
typedef float GLfloat;
#ifdef _WIN32
#include <windows.h>
#define GLAPI __stdcall
static unsigned long last_hr() { return (unsigned long)GetLastError(); }
#else
#define GLAPI
static unsigned long last_hr() { return 0; }
#endif

#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_STATIC_DRAW 0x88E4
#define GL_ARRAY_BUFFER 0x8892
#define GL_UNIFORM_BUFFER 0x8A11
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_GEOMETRY_SHADER 0x8DD9
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLES_ADJACENCY 0x000A
#define GL_TEXTURE_2D 0x0DE1
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_RGBA8 0x8058
#define GL_FALSE 0
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5

// ---------- GL loader ----------
#define GLDECL(ret, name, params) typedef ret (GLAPI *PFN_##name) params; static PFN_##name name
#define LOADGL(name) name = (PFN_##name)SDL_GL_GetProcAddress(#name)

GLDECL(const GLubyte*, glGetString, (GLenum));
GLDECL(GLenum, glGetError, ());
GLDECL(void, glViewport, (GLint, GLint, GLsizei, GLsizei));
GLDECL(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat));
GLDECL(void, glClear, (GLbitfield));
GLDECL(void, glFinish, ());
GLDECL(GLuint, glCreateShader, (GLenum));
GLDECL(void, glShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*));
GLDECL(void, glCompileShader, (GLuint));
GLDECL(void, glGetShaderiv, (GLuint, GLenum, GLint*));
GLDECL(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*));
GLDECL(GLuint, glCreateProgram, ());
GLDECL(void, glAttachShader, (GLuint, GLuint));
GLDECL(void, glLinkProgram, (GLuint));
GLDECL(void, glGetProgramiv, (GLuint, GLenum, GLint*));
GLDECL(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*));
GLDECL(void, glUseProgram, (GLuint));
GLDECL(GLint, glGetUniformBlockIndex, (GLuint, const GLchar*));
GLDECL(void, glUniformBlockBinding, (GLuint, GLuint, GLuint));
GLDECL(void, glGenBuffers, (GLsizei, GLuint*));
GLDECL(void, glBindBuffer, (GLenum, GLuint));
GLDECL(void, glBufferData, (GLenum, long long, const void*, GLenum));
GLDECL(void, glBindBufferBase, (GLenum, GLuint, GLuint));
GLDECL(void, glGenVertexArrays, (GLsizei, GLuint*));
GLDECL(void, glBindVertexArray, (GLuint));
GLDECL(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*));
GLDECL(void, glEnableVertexAttribArray, (GLuint));
GLDECL(void, glGenFramebuffers, (GLsizei, GLuint*));
GLDECL(void, glBindFramebuffer, (GLenum, GLuint));
GLDECL(void, glGenTextures, (GLsizei, GLuint*));
GLDECL(void, glBindTexture, (GLenum, GLuint));
GLDECL(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*));
GLDECL(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint));
GLDECL(GLenum, glCheckFramebufferStatus, (GLenum));
GLDECL(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*));
GLDECL(void, glDrawArrays, (GLenum, GLint, GLsizei));

// ---------- marker log ----------
static SDL_IOStream *g_log = nullptr;
static char g_pkg_sha[128] = "UNAVAILABLE";
static char g_probe_path[16] = "wgl";  // "wgl" | "egl", from scuwpp_meta.txt (hash-covered channel)

static void marker(const char *fmt, ...) {
  char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if (n < 0) return;
  SDL_Log("SCUWPP_PROBE %s", buf);
  if (g_log) {
    SDL_WriteIO(g_log, "SCUWPP_PROBE ", 13);
    SDL_WriteIO(g_log, buf, (size_t)n);
    SDL_WriteIO(g_log, "\n", 1);
    SDL_FlushIO(g_log);
  }
}

static void load_meta() {
  const char *base = SDL_GetBasePath();
  if (!base) return;
  char path[1024];
  snprintf(path, sizeof(path), "%sscuwpp_meta.txt", base);
  size_t size = 0;
  char *contents = (char *)SDL_LoadFile(path, &size);
  if (contents) {
    // line-based parsing: sscanf literal patterns only match at line start,
    // so each line is extracted and matched separately (0.1.0.8 bug: the
    // path= line after package_sha256= was never matched).
    char *line = contents;
    while (line && *line) {
      char *nl = SDL_strchr(line, '\n');
      size_t len = nl ? (size_t)(nl - line) : SDL_strlen(line);
      char buf[256];
      if (len > 0 && len < sizeof(buf)) {
        SDL_memcpy(buf, line, len);
        buf[len] = '\0';
        char val[128];
        if (sscanf(buf, "package_sha256=%127s", val) == 1) {
          snprintf(g_pkg_sha, sizeof(g_pkg_sha), "%s", val);
        }
        char pval[16];
        if (sscanf(buf, "path=%15s", pval) == 1) {
          snprintf(g_probe_path, sizeof(g_probe_path), "%s", pval);
        }
      }
      line = nl ? nl + 1 : nullptr;
    }
    SDL_free(contents);
  }
  /* const, no free needed */
}

static const char *VS_SRC =
  "#version 330 core\n"
  "layout(location=0) in vec2 a_pos;\n"
  "void main(){ gl_Position = vec4(a_pos, 0.0, 1.0); }\n";

static const char *GS_SRC =
  "#version 330 core\n"
  "layout(triangles_adjacency) in;\n"
  "layout(triangle_strip, max_vertices=3) out;\n"
  "void main(){ gl_Position = gl_in[0].gl_Position; EmitVertex(); gl_Position = gl_in[2].gl_Position; EmitVertex(); gl_Position = gl_in[4].gl_Position; EmitVertex(); EndPrimitive(); }\n";

static const char *FS_SRC =
  "#version 330 core\n"
  "layout(std140) uniform Scene { vec4 u_color; };\n"
  "out vec4 o_color;\n"
  "void main(){ o_color = u_color; }\n";

static const char *FS_CONST_SRC =
  "#version 330 core\n"
  "out vec4 o_color;\n"
  "void main(){ o_color = vec4(0.2, 0.4, 0.8, 1.0); }\n";

// verdict communicated back to iterate()
static int g_result = -1;  // -1 = not run, 0 = PASS, 1 = FAIL/BLOCKED

static void run_probe() {
  const bool egl = SDL_strcmp(g_probe_path, "egl") == 0;

  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  if (egl) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
  } else {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  }
  const char *requested = egl ? "OpenGLES 3.2" : "OpenGL 3.3 core";
  marker("package_sha256=%s", g_pkg_sha);
  marker("sdl=%s mesa=%s path=%s", SDL_GetRevision(), "26.3.1", egl ? "egl" : "wgl");

  marker("stage=window_create begin");
  SDL_Window *win = SDL_CreateWindow("SCUWPP probe", 1280, 720,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (!win) {
    marker("result=FAIL stage=window hr=%lu sdl_error=%s", last_hr(), SDL_GetError());
    g_result = 1;
    return;
  }
  marker("stage=window_create ok");

  marker("stage=context_create begin");
  SDL_GLContext ctx = SDL_GL_CreateContext(win);
  if (!ctx) {
    marker("context requested=%s obtained=NONE hr=%lu sdl_error=%s", requested, last_hr(), SDL_GetError());
    marker("result=FAIL stage=context hr=%lu", last_hr());
    g_result = 1;
    SDL_DestroyWindow(win);
    return;
  }
  marker("stage=context_create ok");

  LOADGL(glGetString);
  LOADGL(glGetError);
  LOADGL(glViewport);
  LOADGL(glClearColor);
  LOADGL(glClear);
  LOADGL(glFinish);
  LOADGL(glCreateShader);
  LOADGL(glShaderSource);
  LOADGL(glCompileShader);
  LOADGL(glGetShaderiv);
  LOADGL(glGetShaderInfoLog);
  LOADGL(glCreateProgram);
  LOADGL(glAttachShader);
  LOADGL(glLinkProgram);
  LOADGL(glGetProgramiv);
  LOADGL(glGetProgramInfoLog);
  LOADGL(glUseProgram);
  LOADGL(glGetUniformBlockIndex);
  LOADGL(glUniformBlockBinding);
  LOADGL(glGenBuffers);
  LOADGL(glBindBuffer);
  LOADGL(glBufferData);
  LOADGL(glBindBufferBase);
  LOADGL(glGenVertexArrays);
  LOADGL(glBindVertexArray);
  LOADGL(glVertexAttribPointer);
  LOADGL(glEnableVertexAttribArray);
  LOADGL(glGenFramebuffers);
  LOADGL(glBindFramebuffer);
  LOADGL(glGenTextures);
  LOADGL(glBindTexture);
  LOADGL(glTexImage2D);
  LOADGL(glFramebufferTexture2D);
  LOADGL(glCheckFramebufferStatus);
  LOADGL(glReadPixels);
  LOADGL(glDrawArrays);

  const char *v_vendor = glGetString ? (const char *)glGetString(GL_VENDOR) : "?";
  const char *v_renderer = glGetString ? (const char *)glGetString(GL_RENDERER) : "?";
  const char *v_version = glGetString ? (const char *)glGetString(GL_VERSION) : "?";
  marker("context requested=%s obtained=%s", requested, v_version);
  marker("vendor=%s renderer=%s version=%s", v_vendor, v_renderer, v_version);

  auto compile = [&](GLenum type, const char *name, const char *src) -> GLuint {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint status = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &status);
    marker("shader name=%s status=%d", name, status);
    if (status != 1) {
      char log[1024];
      GLsizei len = 0;
      glGetShaderInfoLog(sh, sizeof(log), &len, log);
      marker("shader name=%s log=%s", name, log);
    }
    return status == 1 ? sh : 0;
  };

  GLuint vs = compile(GL_VERTEX_SHADER, "probe.vs", VS_SRC);
  GLuint fs = compile(GL_FRAGMENT_SHADER, "probe.fs", FS_SRC);
  const bool desktop = !egl;
  GLuint gs = 0;
  if (desktop) {
    gs = compile(GL_GEOMETRY_SHADER, "probe.gs_adjacency", GS_SRC);
  } else {
    marker("shader name=probe.gs_adjacency status=SKIPPED (GLES path has no geometry shaders)");
  }
  if (!vs || !fs || (desktop && !gs)) {
    marker("result=FAIL stage=shader hr=0");
    g_result = 1;
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    return;
  }

  GLuint prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  if (desktop && gs) glAttachShader(prog, gs);
  glLinkProgram(prog);
  GLint lstatus = 0;
  glGetProgramiv(prog, GL_LINK_STATUS, &lstatus);
  marker("shader name=probe.program status=%d", lstatus);
  if (lstatus != 1) {
    char log[1024];
    GLsizei len = 0;
    glGetProgramInfoLog(prog, sizeof(log), &len, log);
    marker("shader name=probe.program log=%s", log);
    marker("result=FAIL stage=link hr=0");
    g_result = 1;
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    return;
  }
  // diag programs: plain (constant FS, no UBO, no GS) and ubo (UBO FS, no GS)
  auto link_prog = [&](GLuint a, GLuint b, const char *name) -> GLuint {
    GLuint pr = glCreateProgram();
    glAttachShader(pr, a);
    glAttachShader(pr, b);
    glLinkProgram(pr);
    GLint st = 0;
    glGetProgramiv(pr, GL_LINK_STATUS, &st);
    marker("shader name=%s status=%d", name, st);
    if (st != 1) {
      char log[1024];
      GLsizei len = 0;
      glGetProgramInfoLog(pr, sizeof(log), &len, log);
      marker("shader name=%s log=%s", name, log);
    }
    return st == 1 ? pr : 0;
  };
  GLuint fs_const = compile(GL_FRAGMENT_SHADER, "probe.fs_const", FS_CONST_SRC);
  GLuint prog_plain = fs_const ? link_prog(vs, fs_const, "probe.plainprogram") : 0;
  GLuint prog_ubo = link_prog(vs, fs, "probe.uboprogram");
  glUseProgram(prog);

  // std140 UBO with a known color
  const float color[4] = { 0.2f, 0.4f, 0.8f, 1.0f };
  GLuint ubo = 0;
  glGenBuffers(1, &ubo);
  glBindBuffer(GL_UNIFORM_BUFFER, ubo);
  glBufferData(GL_UNIFORM_BUFFER, sizeof(color), color, GL_STATIC_DRAW);
  GLint ubi = glGetUniformBlockIndex(prog, "Scene");
  if (ubi < 0) {
    marker("shader name=std140_ubo status=0 log=uniform block 'Scene' not found");
    marker("result=FAIL stage=ubo hr=0");
    g_result = 1;
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    return;
  }
  glUniformBlockBinding(prog, (GLuint)ubi, 0);
  GLint ubi2 = prog_ubo ? glGetUniformBlockIndex(prog_ubo, "Scene") : -1;
  if (prog_ubo && ubi2 >= 0) glUniformBlockBinding(prog_ubo, (GLuint)ubi2, 0);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
  marker("shader name=std140_ubo status=1 main_block=%d ubo_block=%d", (int)ubi, (int)ubi2);

  // VAO/VBO: 6 vertices for GL_TRIANGLES_ADJACENCY — the actual triangle is
  // vertices 0, 2, 4 (vertices 1, 3, 5 are adjacency). Layout the big triangle
  // on 0/2/4 so it covers the readback pixel (128,128) = clip (0,0).
  const float verts[12] = { -0.6f, -0.6f,   // 0: triangle A
                              0.6f, 0.6f,   // 1: adjacency
                              0.6f, -0.6f,  // 2: triangle B
                             -0.6f, 0.0f,   // 3: adjacency
                              0.0f, 0.6f,   // 4: triangle C
                              0.6f, 0.0f }; // 5: adjacency
  const float verts_tri[6] = { -0.6f, -0.6f, 0.6f, -0.6f, 0.0f, 0.6f };
  GLuint vao = 0, vbo = 0, vao_tri = 0, vbo_tri = 0;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, 0x1406 /* FLOAT */, GL_FALSE, 2 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);
  glGenVertexArrays(1, &vao_tri);
  glBindVertexArray(vao_tri);
  glGenBuffers(1, &vbo_tri);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_tri);
  glBufferData(GL_ARRAY_BUFFER, sizeof(verts_tri), verts_tri, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, 0x1406 /* FLOAT */, GL_FALSE, 2 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);

  // FBO + pixel readback
  GLuint tex = 0, fbo = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    marker("result=FAIL stage=fbo hr=0");
    g_result = 1;
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    return;
  }
  marker("shader name=probe.fbo status=1");

  glViewport(0, 0, 256, 256);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  const int expected[4] = { 51, 102, 204, 255 };
  bool diag[3] = { false, false, false };
  const char *diag_names[3] = { "gs_ubo", "plain_const_noubo", "plain_ubo" };
  struct { GLuint pr; GLuint use_vao_tri; GLenum mode; GLint count; } diags[3] = {
    { prog, 0, (GLenum)(desktop ? GL_TRIANGLES_ADJACENCY : GL_TRIANGLES), desktop ? 6 : 3 },
    { prog_plain, 1, GL_TRIANGLES, 3 },
    { prog_ubo, 1, GL_TRIANGLES, 3 },
  };
  for (int d = 0; d < 3; d++) {
    if (!diags[d].pr) {
      marker("diag name=%s px=SKIP program_missing", diag_names[d]);
      continue;
    }
    marker("diag name=%s stage=useprogram begin", diag_names[d]);
    glUseProgram(diags[d].pr);
    marker("diag name=%s stage=useprogram ok", diag_names[d]);
    glBindVertexArray(diags[d].use_vao_tri ? vao_tri : vao);
    marker("diag name=%s stage=bindvao ok", diag_names[d]);
    glClear(GL_COLOR_BUFFER_BIT);
    marker("diag name=%s stage=clear ok", diag_names[d]);
    marker("diag name=%s stage=draw begin", diag_names[d]);
    glDrawArrays(diags[d].mode, 0, diags[d].count);
    marker("diag name=%s stage=draw ok", diag_names[d]);
    glFinish();
    marker("diag name=%s stage=finish ok", diag_names[d]);
    unsigned char px[4] = { 0, 0, 0, 0 };
    glReadPixels(128, 128, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    marker("diag name=%s stage=readpixels ok", diag_names[d]);
    diag[d] = SDL_abs((int)px[0] - expected[0]) <= 2 &&
              SDL_abs((int)px[1] - expected[1]) <= 2 &&
              SDL_abs((int)px[2] - expected[2]) <= 2 && px[3] == 255;
    marker("diag name=%s px=%d,%d,%d,%d status=%s", diag_names[d],
           px[0], px[1], px[2], px[3], diag[d] ? "ok" : "MISMATCH");
  }
  glUseProgram(prog);
  const bool rb = diag[0];  // main-path readback statement = GS+UBO variant (now first)
  marker("readback px=(see diag gs_ubo) status=%s", rb ? "ok" : "MISMATCH");

  // back to default framebuffer; present 60 frames while waiting for gamepad input
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  int w = 0, h = 0;
  SDL_GetWindowSizeInPixels(win, &w, &h);
  glViewport(0, 0, w, h);
  glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
  glUseProgram(prog);
  glBindVertexArray(vao);

  bool gamepad_seen = false;
  SDL_JoystickID *joy_ids = SDL_GetJoysticks(nullptr);
  Uint32 joy_count = 0;
  if (joy_ids) { for (Uint32 i = 0; joy_ids[i]; i++) joy_count++; SDL_free(joy_ids); }
  SDL_JoystickID *pad_ids = SDL_GetGamepads(nullptr);
  Uint32 pad_count = 0;
  SDL_JoystickID first_pad_id = 0;
  if (pad_ids) { for (Uint32 i = 0; pad_ids[i]; i++) { pad_count++; if (i == 0) first_pad_id = pad_ids[0]; } SDL_free(pad_ids); }
  marker("gamepad joysticks=%u gamepads=%u", (unsigned)joy_count, (unsigned)pad_count);
  SDL_Gamepad *pad = nullptr;
  if (pad_count > 0) {
    pad = SDL_OpenGamepad(first_pad_id);
  }
  marker("gamepad id=%d opened=%d open_error=%s", pad ? 0 : 0, pad ? 1 : 0, pad ? "-" : SDL_GetError());
  marker("gamepad wait=120s press-any-button-or-stick");
  const Uint64 deadline = SDL_GetTicks() + 120000;

  int frame = 0;
  bool frames_done = false;
  marker("stage=first_present begin");
  while (true) {
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(desktop ? GL_TRIANGLES_ADJACENCY : GL_TRIANGLES, 0, desktop ? 6 : 3);
    SDL_GL_SwapWindow(win);
    if (frame == 0) marker("stage=first_present ok");
    if (frame < 60) frame++;
    if (frame >= 60) frames_done = true;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && !gamepad_seen) {
        marker("gamepad id=%d button=%d state=%d", ev.gbutton.which, ev.gbutton.button, ev.gbutton.down);
        gamepad_seen = true;
      }
      if (ev.type == SDL_EVENT_QUIT) {
        marker("result=BLOCKED stage=quit-request hr=0");
        g_result = 1;
        if (pad) SDL_CloseGamepad(pad);
        SDL_GL_DestroyContext(ctx);
        SDL_DestroyWindow(win);
        return;
      }
    }

    if (frames_done && gamepad_seen) break;
    if (frames_done && SDL_GetTicks() >= deadline) break;
  }
  glFinish();
  marker("frame index=%d present=ok readback=%s", frame, rb ? "ok" : "MISMATCH");

  if (!gamepad_seen) {
    marker("result=BLOCKED stage=gamepad-wait hr=0");
    g_result = 1;
  } else if (!diag[0] || !diag[1] || !diag[2]) {
    marker("result=FAIL stage=readback hr=0 diag gs_ubo=%d plain_const_noubo=%d plain_ubo=%d",
           (int)diag[0], (int)diag[1], (int)diag[2]);
    g_result = 1;
  } else if (!frames_done) {
    marker("result=FAIL stage=frames hr=0");
    g_result = 1;
  } else {
    marker("result=PASS stage=complete hr=0");
    g_result = 0;
  }

  if (pad) SDL_CloseGamepad(pad);
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
}

// ---------- SDL3 callback entry (SDL_RunApp) ----------
SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
  (void)appstate; (void)argc; (void)argv;
  // Read the meta file FIRST and set the EGL hint BEFORE SDL_Init:
  // WINRT_CreateDevice reads SDL_HINT_VIDEO_FORCE_EGL during SDL_Init(VIDEO)
  // (SDL_winrtvideo.cpp:271) — setting it later has no effect (0.1.0.8 bug #2).
  load_meta();
  const bool force_egl = SDL_strcmp(g_probe_path, "egl") == 0;
  if (force_egl) {
    SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "1");
  }
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
    // log not open yet; SDL_Log only, then fail
    SDL_Log("SCUWPP_PROBE result=BLOCKED stage=sdl_init sdl_error=%s", SDL_GetError());
    return SDL_APP_FAILURE;
  }
  char *pref = SDL_GetPrefPath("SCUWPP", "probe");
  if (pref) {
    char path[1024];
    snprintf(path, sizeof(path), "%sscuwpp_probe.log", pref);
    g_log = SDL_IOFromFile(path, "w");
    SDL_free(pref);
  }
  { int v = SDL_GetVersion(); marker("sdl_init ok version=%d", v); }
  marker("meta path=%s hint_video_force_egl=%s", g_probe_path,
         force_egl ? "1" : "0");
  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
  (void)appstate;
  if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
  return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
  (void)appstate;
  (void)result;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
  (void)appstate;
  static bool done = false;
  if (!done) {
    done = true;
    run_probe();
    if (g_log) { SDL_CloseIO(g_log); g_log = nullptr; }
    SDL_Quit();
    return g_result == 0 ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
  }
  return SDL_APP_SUCCESS;
}
