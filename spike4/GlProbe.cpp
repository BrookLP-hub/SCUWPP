#include <winsock2.h>
#include <windows.h>

#include <winrt/Windows.Storage.h>
#include <winrt/base.h>

#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

#include "GlProbe.h"
#include "Logger.h"

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string safe(const char* value) {
    return value ? std::string(value) : std::string("(null)");
}

std::wstring localStatePath() {
    try {
        return std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
    } catch (const winrt::hresult_error& e) {
        LOG("[gl] LocalFolder query FAILED hr=0x%08lX", static_cast<unsigned long>(e.code().value));
        return {};
    }
}

bool writeText(const std::wstring& path, const std::string& text) {
    if (path.empty()) return false;
    const HANDLE file = ::CreateFile2(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        LOGERR("[gl] CreateFile2 result file");
        return false;
    }
    DWORD written = 0;
    const BOOL ok = ::WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    if (!ok || written != text.size()) LOGERR("[gl] WriteFile result file");
    ::FlushFileBuffers(file);
    ::CloseHandle(file);
    return ok && written == text.size();
}

struct Result {
    std::wstring directory;
    std::vector<std::pair<std::string, std::string>> values;

    void set(const std::string& key, const std::string& value) {
        for (auto& item : values) {
            if (item.first == key) {
                item.second = value;
                return;
            }
        }
        values.emplace_back(key, value);
    }

    std::string get(const std::string& key) const {
        for (const auto& item : values) {
            if (item.first == key) return item.second;
        }
        return "UNKNOWN";
    }

    void write(bool ended) {
        if (directory.empty()) return;
        std::string text = "SCUWPP-GL-START\n";
        for (const auto& item : values) {
            std::string value = item.second;
            std::replace(value.begin(), value.end(), '\n', ' ');
            std::replace(value.begin(), value.end(), '\r', ' ');
            text += item.first + "=" + value + "\n";
        }
        if (ended) text += "SCUWPP-GL-END\n";
        writeText(directory + L"\\scuwpp-gl-result.txt", text);
    }
};

void record(Result& result, const std::string& key, const std::string& value, bool log = true) {
    result.set(key, value);
    if (log) LOG("[gl] %s=%s", key.c_str(), value.c_str());
}

Result* activeResult = nullptr;

LONG WINAPI probeExceptionFilter(EXCEPTION_POINTERS* exception) {
    const DWORD code = exception && exception->ExceptionRecord ? exception->ExceptionRecord->ExceptionCode : 0;
    const void* address = exception && exception->ExceptionRecord ? exception->ExceptionRecord->ExceptionAddress : nullptr;
    LOG("[gl] UNHANDLED_EXCEPTION code=0x%08lX address=%p", static_cast<unsigned long>(code), address);
    if (activeResult) {
        char stage[64];
        std::snprintf(stage, sizeof(stage), "crash-0x%08lX", static_cast<unsigned long>(code));
        record(*activeResult, "FRAME_STAGE", stage);
        activeResult->write(true);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

struct ResultGuard {
    explicit ResultGuard(Result& result) {
        activeResult = &result;
        ::SetUnhandledExceptionFilter(probeExceptionFilter);
    }
    ~ResultGuard() {
        activeResult = nullptr;
        ::SetUnhandledExceptionFilter(nullptr);
    }
};

struct GlApi {
    decltype(&::glGetString) GetString{};
    decltype(&::glGetStringi) GetStringi{};
    decltype(&::glGetIntegerv) GetIntegerv{};
    decltype(&::glGetError) GetError{};
    decltype(&::glClearColor) ClearColor{};
    decltype(&::glClear) Clear{};
    decltype(&::glDrawBuffer) DrawBuffer{};
    decltype(&::glFlush) Flush{};
    decltype(&::glFinish) Finish{};
    decltype(&::glViewport) Viewport{};
    decltype(&::glEnable) Enable{};
    decltype(&::glDisable) Disable{};
    decltype(&::glIsEnabled) IsEnabled{};
    decltype(&::glCreateShader) CreateShader{};
    decltype(&::glShaderSource) ShaderSource{};
    decltype(&::glCompileShader) CompileShader{};
    decltype(&::glGetShaderiv) GetShaderiv{};
    decltype(&::glGetShaderInfoLog) GetShaderInfoLog{};
    decltype(&::glDeleteShader) DeleteShader{};
    decltype(&::glCreateProgram) CreateProgram{};
    decltype(&::glAttachShader) AttachShader{};
    decltype(&::glLinkProgram) LinkProgram{};
    decltype(&::glGetProgramiv) GetProgramiv{};
    decltype(&::glGetProgramInfoLog) GetProgramInfoLog{};
    decltype(&::glUseProgram) UseProgram{};
    decltype(&::glDeleteProgram) DeleteProgram{};
    decltype(&::glGenVertexArrays) GenVertexArrays{};
    decltype(&::glBindVertexArray) BindVertexArray{};
    decltype(&::glDeleteVertexArrays) DeleteVertexArrays{};
    decltype(&::glGenBuffers) GenBuffers{};
    decltype(&::glBindBuffer) BindBuffer{};
    decltype(&::glBufferData) BufferData{};
    decltype(&::glDeleteBuffers) DeleteBuffers{};
    decltype(&::glEnableVertexAttribArray) EnableVertexAttribArray{};
    decltype(&::glVertexAttribPointer) VertexAttribPointer{};
    decltype(&::glDrawArrays) DrawArrays{};
    decltype(&::glGenTextures) GenTextures{};
    decltype(&::glBindTexture) BindTexture{};
    decltype(&::glTexImage2D) TexImage2D{};
    decltype(&::glTexParameteri) TexParameteri{};
    decltype(&::glDeleteTextures) DeleteTextures{};
    decltype(&::glGenFramebuffers) GenFramebuffers{};
    decltype(&::glBindFramebuffer) BindFramebuffer{};
    decltype(&::glDeleteFramebuffers) DeleteFramebuffers{};
    decltype(&::glFramebufferTexture2D) FramebufferTexture2D{};
    decltype(&::glCheckFramebufferStatus) CheckFramebufferStatus{};
    decltype(&::glReadPixels) ReadPixels{};
    decltype(&::glGetUniformBlockIndex) GetUniformBlockIndex{};
    decltype(&::glUniformBlockBinding) UniformBlockBinding{};
    decltype(&::glBindBufferBase) BindBufferBase{};
    decltype(&::glLogicOp) LogicOp{};
};

template <typename T>
void loadGl(T& target, const char* name, std::vector<std::string>& missing) {
    target = reinterpret_cast<T>(SDL_GL_GetProcAddress(name));
    if (!target) missing.emplace_back(name);
}

std::vector<std::string> loadBaseGl(GlApi& gl) {
    std::vector<std::string> missing;
    loadGl(gl.GetString, "glGetString", missing);
    loadGl(gl.GetStringi, "glGetStringi", missing);
    loadGl(gl.GetIntegerv, "glGetIntegerv", missing);
    loadGl(gl.GetError, "glGetError", missing);
    loadGl(gl.ClearColor, "glClearColor", missing);
    loadGl(gl.Clear, "glClear", missing);
    loadGl(gl.DrawBuffer, "glDrawBuffer", missing);
    loadGl(gl.Flush, "glFlush", missing);
    loadGl(gl.Finish, "glFinish", missing);
    loadGl(gl.Viewport, "glViewport", missing);
    loadGl(gl.Enable, "glEnable", missing);
    loadGl(gl.Disable, "glDisable", missing);
    loadGl(gl.IsEnabled, "glIsEnabled", missing);
    loadGl(gl.CreateShader, "glCreateShader", missing);
    loadGl(gl.ShaderSource, "glShaderSource", missing);
    loadGl(gl.CompileShader, "glCompileShader", missing);
    loadGl(gl.GetShaderiv, "glGetShaderiv", missing);
    loadGl(gl.GetShaderInfoLog, "glGetShaderInfoLog", missing);
    loadGl(gl.DeleteShader, "glDeleteShader", missing);
    loadGl(gl.CreateProgram, "glCreateProgram", missing);
    loadGl(gl.AttachShader, "glAttachShader", missing);
    loadGl(gl.LinkProgram, "glLinkProgram", missing);
    loadGl(gl.GetProgramiv, "glGetProgramiv", missing);
    loadGl(gl.GetProgramInfoLog, "glGetProgramInfoLog", missing);
    loadGl(gl.UseProgram, "glUseProgram", missing);
    loadGl(gl.DeleteProgram, "glDeleteProgram", missing);
    loadGl(gl.GenVertexArrays, "glGenVertexArrays", missing);
    loadGl(gl.BindVertexArray, "glBindVertexArray", missing);
    loadGl(gl.DeleteVertexArrays, "glDeleteVertexArrays", missing);
    loadGl(gl.GenBuffers, "glGenBuffers", missing);
    loadGl(gl.BindBuffer, "glBindBuffer", missing);
    loadGl(gl.BufferData, "glBufferData", missing);
    loadGl(gl.DeleteBuffers, "glDeleteBuffers", missing);
    loadGl(gl.EnableVertexAttribArray, "glEnableVertexAttribArray", missing);
    loadGl(gl.VertexAttribPointer, "glVertexAttribPointer", missing);
    loadGl(gl.DrawArrays, "glDrawArrays", missing);
    loadGl(gl.GenFramebuffers, "glGenFramebuffers", missing);
    loadGl(gl.BindFramebuffer, "glBindFramebuffer", missing);
    loadGl(gl.DeleteFramebuffers, "glDeleteFramebuffers", missing);
    loadGl(gl.FramebufferTexture2D, "glFramebufferTexture2D", missing);
    loadGl(gl.CheckFramebufferStatus, "glCheckFramebufferStatus", missing);
    loadGl(gl.ReadPixels, "glReadPixels", missing);
    return missing;
}

void loadFeatureGl(GlApi& gl, std::vector<std::string>& missing) {
    loadGl(gl.GenTextures, "glGenTextures", missing);
    loadGl(gl.BindTexture, "glBindTexture", missing);
    loadGl(gl.TexImage2D, "glTexImage2D", missing);
    loadGl(gl.TexParameteri, "glTexParameteri", missing);
    loadGl(gl.DeleteTextures, "glDeleteTextures", missing);
    loadGl(gl.GetUniformBlockIndex, "glGetUniformBlockIndex", missing);
    loadGl(gl.UniformBlockBinding, "glUniformBlockBinding", missing);
    loadGl(gl.BindBufferBase, "glBindBufferBase", missing);
    loadGl(gl.LogicOp, "glLogicOp", missing);
}

template <typename... T>
bool available(T... functions) {
    return (... && (functions != nullptr));
}

std::string join(const std::vector<std::string>& values) {
    std::string result;
    for (const auto& value : values) {
        if (!result.empty()) result += ",";
        result += value;
    }
    return result;
}

std::string glErrors(GlApi& gl) {
    if (!gl.GetError) return "glGetError missing";
    std::string result;
    for (int i = 0; i < 8; ++i) {
        const GLenum error = gl.GetError();
        if (error == GL_NO_ERROR) break;
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "0x%04x", static_cast<unsigned>(error));
        if (!result.empty()) result += ",";
        result += buffer;
    }
    return result;
}

GLuint compileShader(GlApi& gl, GLenum type, const char* source, const char* label) {
    const GLuint shader = gl.CreateShader(type);
    if (!shader) {
        LOG("[gl] %s glCreateShader failed: %s", label, glErrors(gl).c_str());
        return 0;
    }
    gl.ShaderSource(shader, 1, &source, nullptr);
    gl.CompileShader(shader);
    GLint compiled = GL_FALSE;
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    GLint length = 0;
    gl.GetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string info;
    if (length > 1) {
        std::vector<GLchar> buffer(static_cast<size_t>(length), '\0');
        gl.GetShaderInfoLog(shader, length, nullptr, buffer.data());
        info = buffer.data();
    }
    if (compiled != GL_TRUE) {
        LOG("[gl] %s compile FAILED: %s", label, info.c_str());
        gl.DeleteShader(shader);
        return 0;
    }
    if (!info.empty()) LOG("[gl] %s compiler log: %s", label, info.c_str());
    return shader;
}

GLuint linkProgram(GlApi& gl, std::initializer_list<GLuint> shaders, const char* label) {
    const GLuint program = gl.CreateProgram();
    if (!program) return 0;
    for (const GLuint shader : shaders) {
        if (shader) gl.AttachShader(program, shader);
    }
    gl.LinkProgram(program);
    GLint linked = GL_FALSE;
    gl.GetProgramiv(program, GL_LINK_STATUS, &linked);
    GLint length = 0;
    gl.GetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::string info;
    if (length > 1) {
        std::vector<GLchar> buffer(static_cast<size_t>(length), '\0');
        gl.GetProgramInfoLog(program, length, nullptr, buffer.data());
        info = buffer.data();
    }
    if (linked != GL_TRUE) {
        LOG("[gl] %s link FAILED: %s", label, info.c_str());
        gl.DeleteProgram(program);
        return 0;
    }
    if (!info.empty()) LOG("[gl] %s linker log: %s", label, info.c_str());
    return program;
}

const char* const vertexSource = R"GLSL(#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec3 color;
out vec3 vColor;
void main() {
    vColor = color;
    gl_Position = vec4(position, 0.0, 1.0);
}
)GLSL";

const char* const fragmentSource = R"GLSL(#version 330 core
in vec3 vColor;
out vec4 color;
void main() {
    color = vec4(vColor, 1.0);
}
)GLSL";

const char* const geometrySource = R"GLSL(#version 330 core
layout(triangles) in;
layout(triangle_strip, max_vertices=3) out;
in vec3 vColor[];
out vec3 fColor;
void main() {
    for (int i = 0; i < 3; ++i) {
        gl_Position = gl_in[i].gl_Position;
        fColor = vColor[i];
        EmitVertex();
    }
    EndPrimitive();
}
)GLSL";

const char* const geometryFragmentSource = R"GLSL(#version 330 core
in vec3 fColor;
out vec4 color;
void main() {
    color = vec4(fColor, 1.0);
}
)GLSL";

const char* const uboFragmentSource = R"GLSL(#version 330 core
layout(std140) uniform ProbeBlock {
    vec4 tint;
};
in vec3 vColor;
out vec4 color;
void main() {
    color = vec4(vColor, 1.0) * tint;
}
)GLSL";

const char* const minimalVertexSource = R"GLSL(#version 330 core
void main() {
    vec2 position = vec2(float(gl_VertexID) * 2.0 - 1.0, -1.0);
    if (gl_VertexID == 2) position = vec2(-1.0, 3.0);
    gl_Position = vec4(position, 0.0, 1.0);
}
)GLSL";

const char* const minimalFragmentSource = R"GLSL(#version 330 core
out vec4 color;
void main() {
    color = vec4(0.20, 0.60, 0.80, 1.0);
}
)GLSL";

struct Programs {
    GLuint minimal = 0;
    GLuint basic = 0;
    GLuint geometry = 0;
    GLuint ubo = 0;
    GLuint minimalVertexShader = 0;
    GLuint minimalFragmentShader = 0;
    GLuint vertexShader = 0;
    GLuint fragmentShader = 0;
    GLuint geometryShader = 0;
    GLuint geometryFragmentShader = 0;
    GLuint uboFragmentShader = 0;
};

void buildMinimalProgram(GlApi& gl, Result& result, Programs& programs) {
    programs.minimalVertexShader = compileShader(gl, GL_VERTEX_SHADER, minimalVertexSource, "minimal vertex");
    programs.minimalFragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, minimalFragmentSource, "minimal fragment");
    programs.minimal = linkProgram(gl, { programs.minimalVertexShader, programs.minimalFragmentShader }, "minimal");
    record(result, "SHADER_MINIMAL", programs.minimal ? "LINKED" : "FAIL");
}

void buildBasicProgram(GlApi& gl, Result& result, Programs& programs) {
    programs.vertexShader = compileShader(gl, GL_VERTEX_SHADER, vertexSource, "basic vertex");
    programs.fragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, fragmentSource, "basic fragment");
    programs.basic = linkProgram(gl, { programs.vertexShader, programs.fragmentShader }, "basic");
    record(result, "SHADER_BASIC", programs.basic ? "LINKED" : "FAIL");
}

void buildAdditionalPrograms(GlApi& gl, Result& result, Programs& programs) {
    if (gl.CreateShader && gl.CreateProgram) {
        programs.geometryShader = compileShader(gl, GL_GEOMETRY_SHADER, geometrySource, "geometry");
        programs.geometryFragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, geometryFragmentSource, "geometry fragment");
        programs.geometry = linkProgram(gl, { programs.vertexShader, programs.geometryShader, programs.geometryFragmentShader }, "geometry");
    }
    record(result, "GEOMETRY_SHADER", programs.geometry ? "LINKED" : "FAIL");

    programs.uboFragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, uboFragmentSource, "UBO fragment");
    programs.ubo = linkProgram(gl, { programs.vertexShader, programs.uboFragmentShader }, "UBO");
    record(result, "UBO_SHADER", programs.ubo ? "PASS" : "FAIL");
}

void destroyPrograms(GlApi& gl, Programs& programs) {
    if (programs.minimal) gl.DeleteProgram(programs.minimal);
    if (programs.basic) gl.DeleteProgram(programs.basic);
    if (programs.geometry) gl.DeleteProgram(programs.geometry);
    if (programs.ubo) gl.DeleteProgram(programs.ubo);
    if (programs.minimalVertexShader) gl.DeleteShader(programs.minimalVertexShader);
    if (programs.minimalFragmentShader) gl.DeleteShader(programs.minimalFragmentShader);
    if (programs.vertexShader) gl.DeleteShader(programs.vertexShader);
    if (programs.fragmentShader) gl.DeleteShader(programs.fragmentShader);
    if (programs.geometryShader) gl.DeleteShader(programs.geometryShader);
    if (programs.geometryFragmentShader) gl.DeleteShader(programs.geometryFragmentShader);
    if (programs.uboFragmentShader) gl.DeleteShader(programs.uboFragmentShader);
}

void preloadMesaDlls(Result& result) {
    struct Item { const wchar_t* name; const char* key; };
    const Item items[] = {
        { L"z-1.dll", "MESA_Z_LOAD" },
        { L"libgallium_wgl.dll", "MESA_GALLIUM_LOAD" },
        { L"opengl32.dll", "MESA_OPENGL32_LOAD" }
    };
    bool allOk = true;
    for (const auto& item : items) {
        ::SetLastError(ERROR_SUCCESS);
        const HMODULE module = ::LoadPackagedLibrary(item.name, 0);
        const DWORD error = ::GetLastError();
        const bool ok = module != nullptr;
        allOk = allOk && ok;
        char value[96];
        std::snprintf(value, sizeof(value), "%s gle=%lu", ok ? "PASS" : "FAIL", static_cast<unsigned long>(error));
        record(result, item.key, value);
    }
    record(result, "MESA_PRELOAD", allOk ? "PASS" : "FAIL");
}

void logContextInfo(GlApi& gl, Result& result) {
    record(result, "GL_VERSION", safe(reinterpret_cast<const char*>(gl.GetString(GL_VERSION))));
    record(result, "GL_SHADING_LANGUAGE_VERSION", safe(reinterpret_cast<const char*>(gl.GetString(GL_SHADING_LANGUAGE_VERSION))));
    record(result, "GL_VENDOR", safe(reinterpret_cast<const char*>(gl.GetString(GL_VENDOR))));
    record(result, "GL_RENDERER", safe(reinterpret_cast<const char*>(gl.GetString(GL_RENDERER))));

    GLint major = 0;
    GLint minor = 0;
    GLint profile = 0;
    gl.GetIntegerv(GL_MAJOR_VERSION, &major);
    gl.GetIntegerv(GL_MINOR_VERSION, &minor);
    gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    record(result, "GL_MAJOR_VERSION", std::to_string(major));
    record(result, "GL_MINOR_VERSION", std::to_string(minor));
    record(result, "GL_PROFILE", (profile & GL_CONTEXT_CORE_PROFILE_BIT) ? "CORE" : "UNKNOWN");

    GLint count = 0;
    gl.GetIntegerv(GL_NUM_EXTENSIONS, &count);
    std::string extensions;
    for (GLint i = 0; i < count; ++i) {
        const GLubyte* extension = gl.GetStringi(GL_EXTENSIONS, static_cast<GLuint>(i));
        if (!extension) continue;
        if (!extensions.empty()) extensions += "\n";
        extensions += reinterpret_cast<const char*>(extension);
    }
    record(result, "GL_EXTENSION_COUNT", std::to_string(count));
    writeText(result.directory + L"\\scuwpp-gl-extensions.txt", extensions);
    LOG("[gl] extensions written to scuwpp-gl-extensions.txt");
}

std::string drawAndCheck(GlApi& gl, GLuint program, GLuint vao) {
    gl.UseProgram(program);
    gl.BindVertexArray(vao);
    gl.DrawArrays(GL_TRIANGLES, 0, 3);
    return glErrors(gl);
}

void appendErrors(std::string& target, const std::string& errors) {
    if (errors.empty()) return;
    if (!target.empty()) target += ",";
    target += errors;
}

std::string enumText(GLint value) {
    char text[32];
    std::snprintf(text, sizeof(text), "0x%04x", static_cast<unsigned>(value));
    return text;
}

struct OffscreenTarget {
    GLuint framebuffer = 0;
    GLuint texture = 0;
};

std::string createOffscreenTarget(GlApi& gl, OffscreenTarget& target) {
    gl.GenTextures(1, &target.texture);
    gl.BindTexture(GL_TEXTURE_2D, target.texture);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl.GenFramebuffers(1, &target.framebuffer);
    gl.BindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.texture, 0);
    const GLenum status = gl.CheckFramebufferStatus(GL_FRAMEBUFFER);
    std::string errors = glErrors(gl);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        appendErrors(errors, "framebuffer status " + enumText(static_cast<GLint>(status)));
    }
    return errors;
}

void destroyOffscreenTarget(GlApi& gl, OffscreenTarget& target) {
    if (target.framebuffer) gl.DeleteFramebuffers(1, &target.framebuffer);
    if (target.texture) gl.DeleteTextures(1, &target.texture);
    target.framebuffer = 0;
    target.texture = 0;
}

template <typename Mark>
void flushFinish(GlApi& gl, Mark mark, const std::string& prefix) {
    mark(prefix + "-flush-start");
    gl.Flush();
    mark(prefix + "-flush-returned");
    mark(prefix + "-finish-start");
    gl.Finish();
    mark(prefix + "-finish-returned");
}

std::string readPixel(GlApi& gl, GLint x, GLint y) {
    GLubyte pixel[4] = {};
    gl.ReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    char text[96];
    std::snprintf(text, sizeof(text), "%u,%u,%u,%u",
        static_cast<unsigned>(pixel[0]), static_cast<unsigned>(pixel[1]),
        static_cast<unsigned>(pixel[2]), static_cast<unsigned>(pixel[3]));
    return text;
}

template <typename Mark>
std::string drawOffscreenStage(GlApi& gl, OffscreenTarget& target, GLuint program, GLuint vao,
    Result& result, Mark mark, const std::string& prefix, const std::string& pixelKey,
    float red, float green, float blue, const std::string& expectedPixel = {}) {
    if (!target.framebuffer || !program || !vao) return "offscreen target, program or VAO unavailable";
    std::string errors;
    gl.BindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    gl.DrawBuffer(GL_COLOR_ATTACHMENT0);
    appendErrors(errors, glErrors(gl));
    gl.Viewport(0, 0, 64, 64);
    gl.ClearColor(red, green, blue, 1.0f);
    mark(prefix + "-clear-start");
    gl.Clear(GL_COLOR_BUFFER_BIT);
    mark(prefix + "-clear-returned");
    mark(prefix + "-draw-start");
    appendErrors(errors, drawAndCheck(gl, program, vao));
    mark(prefix + "-draw-returned");
    flushFinish(gl, mark, prefix);
    appendErrors(errors, glErrors(gl));
    mark(prefix + "-read-start");
    const std::string pixel = readPixel(gl, 32, 32);
    mark(prefix + "-read-returned");
    record(result, pixelKey, pixel);
    appendErrors(errors, glErrors(gl));
    if (!expectedPixel.empty() && pixel != expectedPixel) appendErrors(errors, "unexpected pixel " + pixel);
    mark(prefix + "-unbind-start");
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    mark(prefix + "-unbind-returned");
    return errors;
}

}

int SDLCALL runGlProbe(int, char**) {
    Result result;
    result.directory = localStatePath();
    ResultGuard resultGuard(result);
    record(result, "SDL_INIT", "NOT_TESTED");
    record(result, "GL_CONTEXT", "NOT_TESTED");
    record(result, "SHADER_MINIMAL", "NOT_TESTED");
    record(result, "SHADER_BASIC", "NOT_TESTED");
    record(result, "GEOMETRY_SHADER", "NOT_TESTED");
    record(result, "UBO", "NOT_TESTED");
    record(result, "INTEGER_TEXTURE", "NOT_TESTED");
    record(result, "LOGIC_OP", "NOT_TESTED");
    record(result, "SRGB", "NOT_TESTED");
    record(result, "INPUT", "NOT_TESTED");
    record(result, "FRAME_STAGE", "NOT_TESTED");
    record(result, "STAGE_A", "NOT_TESTED");
    record(result, "STAGE_B1", "NOT_TESTED");
    record(result, "STAGE_B2M", "NOT_TESTED");
    record(result, "STAGE_B2", "NOT_TESTED");
    record(result, "STAGE_B2P", "NOT_TESTED");
    record(result, "STAGE_C", "NOT_TESTED");
    record(result, "STAGE_D", "NOT_TESTED");
    result.write(false);
    const auto frameStage = [&result](const std::string& stage) {
        record(result, "FRAME_STAGE", stage);
        result.write(false);
    };

    preloadMesaDlls(result);
    ::SetEnvironmentVariableW(L"GALLIUM_DRIVER", L"d3d12");
    ::SetEnvironmentVariableW(L"MESA_DEBUG", L"1");
    ::SetEnvironmentVariableW(L"MESA_SHADER_CACHE_DISABLE", L"true");
    ::SetEnvironmentVariableW(L"LIBGL_DEBUG", L"verbose");

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        record(result, "SDL_INIT", "FAIL " + safe(SDL_GetError()));
        result.write(true);
        LOG("=== SCUWPP Spike 4 GL end: context=NOT_TESTED basic=NOT_TESTED frames=0 ===");
        return 2;
    }
    record(result, "SDL_INIT", "PASS");

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 1);

    SDL_Window* window = SDL_CreateWindow("SCUWPP Mesa GL probe", 1280, 720, SDL_WINDOW_OPENGL);
    if (!window) {
        record(result, "WINDOW", "FAIL " + safe(SDL_GetError()));
        result.write(true);
        LOG("=== SCUWPP Spike 4 GL end: context=FAIL basic=NOT_TESTED frames=0 ===");
        SDL_Quit();
        return 3;
    }
    record(result, "WINDOW", "PASS");
    SDL_ShowWindow(window);

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        record(result, "GL_CONTEXT", "FAIL " + safe(SDL_GetError()));
        result.write(true);
        LOG("=== SCUWPP Spike 4 GL end: context=FAIL basic=NOT_TESTED frames=0 ===");
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 4;
    }
    record(result, "GL_CONTEXT", "PASS");
    const bool swapIntervalOk = SDL_GL_SetSwapInterval(0);
    int actualSwapInterval = -1;
    const bool swapIntervalReadOk = SDL_GL_GetSwapInterval(&actualSwapInterval);
    record(result, "SWAP_INTERVAL", swapIntervalOk ? "PASS" : "FAIL " + safe(SDL_GetError()));
    record(result, "SWAP_INTERVAL_ACTUAL", swapIntervalReadOk ? std::to_string(actualSwapInterval) : "FAIL " + safe(SDL_GetError()));

    GlApi gl;
    const std::vector<std::string> missingBase = loadBaseGl(gl);
    std::vector<std::string> missingFeatures;
    loadFeatureGl(gl, missingFeatures);
    record(result, "GL_MISSING_BASE", missingBase.empty() ? "NONE" : join(missingBase), !missingBase.empty());
    record(result, "GL_MISSING_FEATURES", missingFeatures.empty() ? "NONE" : join(missingFeatures), !missingFeatures.empty());
    if (!missingBase.empty()) {
        record(result, "GL_CONTEXT", "FAIL required entry points missing");
        result.write(true);
        LOG("=== SCUWPP Spike 4 GL end: context=FAIL basic=FAIL frames=0 ===");
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 5;
    }

    logContextInfo(gl, result);
    GLint contextMajor = 0;
    GLint contextMinor = 0;
    GLint contextProfile = 0;
    gl.GetIntegerv(GL_MAJOR_VERSION, &contextMajor);
    gl.GetIntegerv(GL_MINOR_VERSION, &contextMinor);
    gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &contextProfile);
    const bool versionOk = contextMajor > 3 || (contextMajor == 3 && contextMinor >= 3);
    const bool coreOk = (contextProfile & GL_CONTEXT_CORE_PROFILE_BIT) != 0;
    if (!versionOk || !coreOk) {
        record(result, "GL_CONTEXT", "FAIL required desktop OpenGL 3.3 Core");
        result.write(true);
        LOG("=== SCUWPP Spike 4 GL end: context=FAIL basic=NOT_TESTED frames=0 ===");
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 7;
    }

    int actualDoubleBuffer = 0;
    SDL_GL_GetAttribute(SDL_GL_DOUBLEBUFFER, &actualDoubleBuffer);
    record(result, "DOUBLEBUFFER_ACTUAL", std::to_string(actualDoubleBuffer));
    GLint initialDrawBuffer = 0;
    gl.GetIntegerv(GL_DRAW_BUFFER, &initialDrawBuffer);
    record(result, "DRAW_BUFFER_BEFORE", enumText(initialDrawBuffer));
    record(result, "DRAW_BUFFER_BEFORE_ERRORS", glErrors(gl));

    frameStage("A-flush-start");
    gl.Flush();
    frameStage("A-flush-returned");
    const std::string stageAErrors = glErrors(gl);
    record(result, "STAGE_A", stageAErrors.empty() ? "PASS" : "FAIL " + stageAErrors);

    gl.DrawBuffer(GL_BACK);
    const std::string backErrors = glErrors(gl);
    GLint actualDrawBuffer = 0;
    gl.GetIntegerv(GL_DRAW_BUFFER, &actualDrawBuffer);
    record(result, "DRAW_BUFFER_AFTER", enumText(actualDrawBuffer));
    record(result, "DRAW_BUFFER_BACK_ERRORS", backErrors);

    int width = 1;
    int height = 1;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    record(result, "WINDOW_PIXELS", std::to_string(width) + "x" + std::to_string(height));

    OffscreenTarget offscreen;
    std::string b1Errors;
    frameStage("B1-setup-start");
    if (available(gl.GenTextures, gl.BindTexture, gl.TexImage2D, gl.TexParameteri, gl.DeleteTextures)) {
        b1Errors = createOffscreenTarget(gl, offscreen);
    } else {
        b1Errors = "texture entry points missing";
    }
    frameStage("B1-setup-returned");
    record(result, "B1_SETUP", b1Errors.empty() ? "PASS" : "FAIL " + b1Errors);
    if (b1Errors.empty()) {
        gl.DrawBuffer(GL_COLOR_ATTACHMENT0);
        appendErrors(b1Errors, glErrors(gl));
        gl.Viewport(0, 0, 64, 64);
        gl.ClearColor(0.10f, 0.40f, 0.70f, 1.0f);
        frameStage("B1-clear-start");
        gl.Clear(GL_COLOR_BUFFER_BIT);
        frameStage("B1-clear-returned");
        flushFinish(gl, frameStage, "B1");
        appendErrors(b1Errors, glErrors(gl));
        frameStage("B1-read-start");
        const std::string pixel = readPixel(gl, 32, 32);
        frameStage("B1-read-returned");
        record(result, "B1_PIXEL", pixel);
        appendErrors(b1Errors, glErrors(gl));
        if (pixel != "25,102,178,255") appendErrors(b1Errors, "unexpected pixel " + pixel);
    }
    frameStage("B1-unbind-start");
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    frameStage("B1-unbind-returned");
    record(result, "STAGE_B1", b1Errors.empty() ? "PASS" : "FAIL " + b1Errors);

    int actualMajor = 0;
    int actualMinor = 0;
    int actualProfile = 0;
    int actualSrgb = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &actualMajor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &actualMinor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &actualProfile);
    SDL_GL_GetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, &actualSrgb);
    LOG("[gl] SDL actual context=%d.%d profile=0x%x sRGB=%d", actualMajor, actualMinor, actualProfile, actualSrgb);

    Programs programs;
    buildMinimalProgram(gl, result, programs);
    GLuint minimalVao = 0;
    if (programs.minimal) {
        gl.GenVertexArrays(1, &minimalVao);
        gl.BindVertexArray(minimalVao);
    }
    const std::string b2mErrors = drawOffscreenStage(gl, offscreen, programs.minimal, minimalVao,
        result, frameStage, "B2M", "B2M_PIXEL", 0.02f, 0.03f, 0.04f, "51,153,204,255");
    record(result, "STAGE_B2M", b2mErrors.empty() ? "PASS" : "FAIL " + b2mErrors);
    if (minimalVao) gl.DeleteVertexArrays(1, &minimalVao);

    buildBasicProgram(gl, result, programs);
    GLuint vao = 0;
    GLuint vertexBuffer = 0;
    const float vertices[] = {
        -0.65f, -0.55f, 1.0f, 0.15f, 0.10f,
         0.65f, -0.55f, 0.10f, 1.0f, 0.20f,
         0.00f,  0.65f, 0.15f, 0.35f, 1.0f
    };
    if (programs.basic) {
        gl.GenVertexArrays(1, &vao);
        gl.GenBuffers(1, &vertexBuffer);
        gl.BindVertexArray(vao);
        gl.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        gl.BufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        gl.EnableVertexAttribArray(0);
        gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(0));
        gl.EnableVertexAttribArray(1);
        gl.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
        const std::string errors = glErrors(gl);
        if (!errors.empty()) {
            record(result, "SHADER_BASIC", "FAIL setup " + errors);
            gl.DeleteProgram(programs.basic);
            programs.basic = 0;
        }
    }

    const std::string b2Errors = drawOffscreenStage(gl, offscreen, programs.basic, vao,
        result, frameStage, "B2", "B2_PIXEL", 0.05f, 0.20f, 0.30f);
    record(result, "STAGE_B2", b2Errors.empty() ? "PASS" : "FAIL " + b2Errors);

    buildAdditionalPrograms(gl, result, programs);
    const std::string b2pErrors = drawOffscreenStage(gl, offscreen, programs.basic, vao,
        result, frameStage, "B2P", "B2P_PIXEL", 0.07f, 0.10f, 0.15f);
    record(result, "STAGE_B2P", b2pErrors.empty() ? "PASS" : "FAIL " + b2pErrors);

    std::string cErrors;
    gl.DrawBuffer(GL_BACK);
    appendErrors(cErrors, glErrors(gl));
    GLint cDrawBuffer = 0;
    gl.GetIntegerv(GL_DRAW_BUFFER, &cDrawBuffer);
    record(result, "C_DRAW_BUFFER", enumText(cDrawBuffer));
    gl.Viewport(0, 0, width, height);
    gl.ClearColor(0.20f, 0.10f, 0.35f, 1.0f);
    frameStage("C-clear-start");
    gl.Clear(GL_COLOR_BUFFER_BIT);
    frameStage("C-clear-returned");
    flushFinish(gl, frameStage, "C");
    appendErrors(cErrors, glErrors(gl));
    record(result, "STAGE_C", cErrors.empty() ? "PASS" : "FAIL " + cErrors);

    std::string dErrors;
    if (programs.basic && vao) {
        gl.DrawBuffer(GL_BACK);
        appendErrors(dErrors, glErrors(gl));
        frameStage("D-draw-start");
        appendErrors(dErrors, drawAndCheck(gl, programs.basic, vao));
        frameStage("D-draw-returned");
        flushFinish(gl, frameStage, "D");
        appendErrors(dErrors, glErrors(gl));
        frameStage("D-swap-start");
        const bool stageDSwapped = SDL_GL_SwapWindow(window);
        frameStage("D-swap-returned");
        if (!stageDSwapped) appendErrors(dErrors, safe(SDL_GetError()));
    } else {
        dErrors = "basic program or VAO unavailable";
    }
    record(result, "STAGE_D", dErrors.empty() ? "PASS" : "FAIL " + dErrors);

    if (programs.geometry && vao) {
        const std::string errors = drawAndCheck(gl, programs.geometry, vao);
        record(result, "GEOMETRY_SHADER", errors.empty() ? "PASS" : "FAIL draw " + errors);
    }

    GLuint ubo = 0;
    if (programs.ubo && vao && available(gl.GetUniformBlockIndex, gl.UniformBlockBinding, gl.BindBufferBase)) {
        const GLuint block = gl.GetUniformBlockIndex(programs.ubo, "ProbeBlock");
        if (block == GL_INVALID_INDEX) {
            record(result, "UBO", "FAIL block not found");
        } else {
            const float tint[] = { 0.85f, 0.90f, 1.0f, 1.0f };
            gl.GenBuffers(1, &ubo);
            gl.BindBuffer(GL_UNIFORM_BUFFER, ubo);
            gl.BufferData(GL_UNIFORM_BUFFER, sizeof(tint), tint, GL_STATIC_DRAW);
            gl.UniformBlockBinding(programs.ubo, block, 0);
            gl.BindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
            const std::string errors = drawAndCheck(gl, programs.ubo, vao);
            record(result, "UBO", errors.empty() ? "PASS" : "FAIL draw " + errors);
        }
    } else {
        record(result, "UBO", programs.ubo ? "NOT_TESTED entry points missing" : "FAIL shader");
    }

    if (available(gl.GenTextures, gl.BindTexture, gl.TexImage2D, gl.TexParameteri, gl.DeleteTextures)) {
        const GLuint pixels[] = { 1, 2, 3, 4 };
        GLuint texture = 0;
        gl.GenTextures(1, &texture);
        gl.BindTexture(GL_TEXTURE_2D, texture);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R32UI, 2, 2, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, pixels);
        const std::string errors = glErrors(gl);
        record(result, "INTEGER_TEXTURE", errors.empty() ? "PASS" : "FAIL " + errors);
        gl.DeleteTextures(1, &texture);
    } else {
        record(result, "INTEGER_TEXTURE", "NOT_TESTED entry points missing");
    }

    if (programs.basic && vao && gl.LogicOp) {
        gl.Enable(GL_COLOR_LOGIC_OP);
        gl.LogicOp(GL_XOR);
        const std::string errors = drawAndCheck(gl, programs.basic, vao);
        const bool enabled = gl.IsEnabled(GL_COLOR_LOGIC_OP) == GL_TRUE;
        gl.Disable(GL_COLOR_LOGIC_OP);
        record(result, "LOGIC_OP", errors.empty() && enabled ? "PASS" : "FAIL " + errors);
    } else {
        record(result, "LOGIC_OP", "NOT_TESTED entry points missing");
    }

    if (programs.basic && vao) {
        gl.Enable(GL_FRAMEBUFFER_SRGB);
        const bool enabled = gl.IsEnabled(GL_FRAMEBUFFER_SRGB) == GL_TRUE;
        const std::string errors = drawAndCheck(gl, programs.basic, vao);
        gl.Disable(GL_FRAMEBUFFER_SRGB);
        record(result, "SRGB", errors.empty() && enabled ? "PASS" : "FAIL " + errors);
    }

    SDL_Gamepad* gamepad = nullptr;
    int gamepadCount = 0;
    SDL_JoystickID* gamepadIds = SDL_GetGamepads(&gamepadCount);
    record(result, "GAMEPADS", std::to_string(gamepadCount));
    if (gamepadIds && gamepadCount > 0) {
        LOG("[gl] gamepad id=%u name=%s", static_cast<unsigned>(gamepadIds[0]), safe(SDL_GetGamepadNameForID(gamepadIds[0])).c_str());
        gamepad = SDL_OpenGamepad(gamepadIds[0]);
        if (!gamepad) record(result, "INPUT", "FAIL " + safe(SDL_GetError()));
    }
    if (gamepadIds) SDL_free(gamepadIds);

    uint64_t frames = 0;
    bool running = true;
    bool havePrevious = false;
    int previousButtons = 0;
    Sint16 previousX = 0;
    Sint16 previousY = 0;
    int currentButtons = 0;
    Sint16 currentX = 0;
    Sint16 currentY = 0;
    const Uint64 started = SDL_GetTicks();
    const Uint64 duration = programs.basic ? 75000 : 5000;
    frameStage("loop-start");
    while (running && SDL_GetTicks() - started < duration) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP ||
                event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
                LOG("[gl] SDL gamepad event type=0x%x", static_cast<unsigned>(event.type));
            }
        }

        if (gamepad) {
            currentButtons =
                (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH) ? 1 : 0) |
                (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST) ? 2 : 0) |
                (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST) ? 4 : 0) |
                (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH) ? 8 : 0);
            currentX = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
            currentY = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
            const bool changed = !havePrevious || currentButtons != previousButtons || currentX != previousX || currentY != previousY;
            if (changed) {
                record(result, "INPUT", havePrevious ? "PASS" : "CONNECTED");
                LOG("[gl] input buttons=0x%x left=(%d,%d)", currentButtons, currentX, currentY);
            }
            havePrevious = true;
            previousButtons = currentButtons;
            previousX = currentX;
            previousY = currentY;
        }

        if (programs.basic && vao) {
            const bool firstFrame = frames == 0;
            const float red = 0.08f + 0.35f * static_cast<float>(currentX + 32768) / 65535.0f;
            const float green = currentButtons ? 0.75f : 0.20f;
            gl.DrawBuffer(GL_BACK);
            std::string errors = glErrors(gl);
            if (firstFrame) frameStage("clear-color-start");
            gl.ClearColor(red, green, 0.35f, 1.0f);
            if (firstFrame) frameStage("clear-start");
            gl.Clear(GL_COLOR_BUFFER_BIT);
            if (firstFrame) frameStage("draw-start");
            appendErrors(errors, drawAndCheck(gl, programs.basic, vao));
            if (firstFrame) frameStage("draw-returned");
            if (firstFrame) {
                frameStage("flush-start");
                gl.Flush();
                frameStage("finish-start");
                gl.Finish();
                frameStage("finish-returned");
                const std::string syncErrors = glErrors(gl);
                if (!syncErrors.empty()) {
                    if (!errors.empty()) errors += ",";
                    errors += syncErrors;
                }
            }
            if (!errors.empty()) {
                record(result, "SHADER_BASIC", "FAIL frame " + errors);
                gl.DeleteProgram(programs.basic);
                programs.basic = 0;
            } else {
                if (firstFrame) frameStage("swap-start");
                const bool swapped = SDL_GL_SwapWindow(window);
                if (firstFrame) frameStage("swap-returned");
                if (!swapped) {
                    record(result, "SHADER_BASIC", "FAIL swap " + safe(SDL_GetError()));
                    gl.DeleteProgram(programs.basic);
                    programs.basic = 0;
                } else {
                    ++frames;
                    if (frames == 1) {
                        record(result, "SHADER_BASIC", "PASS");
                        frameStage("frame-1-complete");
                    }
                }
            }
        }
        if (frames && frames % 300 == 0) {
            record(result, "FRAMES", std::to_string(frames), false);
            result.write(false);
            LOG("[gl] frames=%llu", static_cast<unsigned long long>(frames));
        }
        SDL_Delay(10);
    }

    record(result, "FRAMES", std::to_string(frames));
    const std::string contextStatus = result.get("GL_CONTEXT");
    const std::string basicStatus = result.get("SHADER_BASIC");
    const std::string geometryStatus = result.get("GEOMETRY_SHADER");
    const std::string uboStatus = result.get("UBO");
    const std::string integerStatus = result.get("INTEGER_TEXTURE");
    const std::string logicOpStatus = result.get("LOGIC_OP");
    const std::string srgbStatus = result.get("SRGB");
    const std::string inputStatus = result.get("INPUT");
    char marker[1024];
    std::snprintf(marker, sizeof(marker),
        "=== SCUWPP Spike 4 GL end: context=%s basic=%s geometry=%s ubo=%s integer=%s logicop=%s srgb=%s input=%s frames=%llu (native probe; not engine rendering) ===",
        contextStatus.c_str(), basicStatus.c_str(), geometryStatus.c_str(), uboStatus.c_str(),
        integerStatus.c_str(), logicOpStatus.c_str(), srgbStatus.c_str(), inputStatus.c_str(),
        static_cast<unsigned long long>(frames));
    result.set("FINAL_MARKER", marker);
    result.write(true);
    LOG("%s", marker);

    if (gamepad) SDL_CloseGamepad(gamepad);
    if (ubo) gl.DeleteBuffers(1, &ubo);
    if (vertexBuffer) gl.DeleteBuffers(1, &vertexBuffer);
    if (vao) gl.DeleteVertexArrays(1, &vao);
    destroyOffscreenTarget(gl, offscreen);
    destroyPrograms(gl, programs);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return frames ? 0 : 6;
}
