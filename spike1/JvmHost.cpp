#include "pch.h"
#include "JvmHost.h"
#include "Logger.h"

#include <jni/jni.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

typedef jint(JNICALL* CreateJavaVM_t)(JavaVM**, void**, void*);

namespace Spike1 {

// ---------------------------------------------------------------------------
// W^X / codeGeneration probe
// ---------------------------------------------------------------------------
bool probeCodeGeneration() {
    LOG("[wx] VirtualAllocFromApp(RW) 4096 bytes");
    void* page = ::VirtualAllocFromApp(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!page) {
        LOGERR("[wx] VirtualAllocFromApp");
        return false;
    }
    Log::hex("[wx] page", (unsigned long)(uintptr_t)page);

    // x64: mov eax, 0x1337 ; ret
    unsigned char code[] = {0xB8, 0x37, 0x13, 0x00, 0x00, 0xC3};
    std::memcpy(page, code, sizeof(code));

    DWORD oldProtect = 0;
    LOG("[wx] VirtualProtectFromApp RW -> EXEC");
    if (!::VirtualProtectFromApp(page, 4096, PAGE_EXECUTE, &oldProtect)) {
        LOGERR("[wx] VirtualProtectFromApp(EXEC)");
        ::VirtualFree(page, 0, MEM_RELEASE);
        return false;
    }

    typedef long(*ProbeFn)();
    const long r = ((ProbeFn)page)();
    LOG("[wx] executed generated code, result=0x%lX (%s)", r, r == 0x1337 ? "OK" : "BAD");

    DWORD old2 = 0;
    ::VirtualProtectFromApp(page, 4096, PAGE_READWRITE, &old2);
    ::VirtualFree(page, 0, MEM_RELEASE);
    LOG("[wx] freed");
    return r == 0x1337;
}

// ---------------------------------------------------------------------------
// JNI bootstrap
// ---------------------------------------------------------------------------
static std::wstring utf8ToUtf16(const char* s) {
    const int n = ::MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring w((size_t)(n > 0 ? n - 1 : 0), L'\0');
    if (n > 0) ::MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
    return w;
}

static std::string utf16ToUtf8(const std::wstring& w) {
    const int n = ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(n > 0 ? n - 1 : 0), '\0');
    if (n > 0) ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

static bool logJniException(JNIEnv* env, const char* where) {
    if (!env->ExceptionCheck()) return false;
    jthrowable t = env->ExceptionOccurred();
    env->ExceptionClear();
    jclass cls = env->GetObjectClass(t);
    jmethodID toString = env->GetMethodID(cls, "toString", "()Ljava/lang/String;");
    if (toString) {
        jstring js = (jstring)env->CallObjectMethod(t, toString);
        if (js) {
            const char* cs = env->GetStringUTFChars(js, nullptr);
            LOG("[jni] EXCEPTION at %s: %s", where, cs ? cs : "(null)");
            if (cs) env->ReleaseStringUTFChars(js, cs);
        }
    } else {
        LOG("[jni] EXCEPTION at %s (toString unavailable)", where);
    }
    return true;
}

static bool invokeJavaMain(JNIEnv* env, const char* className, const char* label,
                           const std::string& argument) {
    jclass cls = env->FindClass(className);
    if (logJniException(env, (std::string("FindClass(") + className + ")").c_str())) {
        LOG("[jvm] FindClass(%s) failed - classpath wrong?", className);
        return false;
    }

    jmethodID mainId = env->GetStaticMethodID(cls, "main", "([Ljava/lang/String;)V");
    if (logJniException(env, (std::string("GetStaticMethodID(") + className + ")").c_str())) {
        LOG("[jvm] main([Ljava/lang/String;)V not found on %s", className);
        return false;
    }

    jclass stringCls = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(1, stringCls, nullptr);
    env->SetObjectArrayElement(arr, 0, env->NewStringUTF(argument.c_str()));
    LOG("[jvm] invoking %s", label);
    env->CallStaticVoidMethod(cls, mainId, arr);
    if (logJniException(env, label)) {
        LOG("[jvm] %s threw", label);
        return false;
    }

    LOG("[jvm] %s returned cleanly", label);
    return true;
}

static bool fileExists(const std::wstring& path) {
    HANDLE h = ::CreateFile2(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                             OPEN_EXISTING, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    ::CloseHandle(h);
    return true;
}

static void listDir(const std::wstring& dir, const char* tag) {
    WIN32_FIND_DATAW fd{};
    HANDLE h = ::FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd,
                                   FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) {
        LOG("[diag] %s: FindFirstFileExW failed gle=%lu", tag, GetLastError());
        return;
    }
    int count = 0;
    do {
        if (count < 20) {
            LOG("[diag] %s: %ls%s", tag, fd.cFileName,
                (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? "/" : "");
        }
        count++;
    } while (::FindNextFileW(h, &fd));
    LOG("[diag] %s: total %d entries", tag, count);
    ::FindClose(h);
}

static std::wstring buildExplicitClasspath(const std::wstring& packageRoot) {
    const std::wstring libsDir = packageRoot + L"\\app\\libs";
    WIN32_FIND_DATAW fd{};
    HANDLE h = ::FindFirstFileExW((libsDir + L"\\*.jar").c_str(), FindExInfoBasic, &fd,
                                  FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) {
        LOGERR("[jvm] FindFirstFileExW(app/libs/*.jar)");
        return {};
    }

    std::vector<std::wstring> jars;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            jars.emplace_back(fd.cFileName);
        }
    } while (::FindNextFileW(h, &fd));
    ::FindClose(h);
    std::sort(jars.begin(), jars.end());
    if (jars.empty()) {
        LOG("[jvm] app/libs contains no JAR files");
        return {};
    }

    std::wstring classpath = packageRoot + L"\\app\\lod-engine.jar";
    bool modLoaderFound = false;
    for (const auto& jar : jars) {
        classpath += L";" + libsDir + L"\\" + jar;
        if (jar.rfind(L"mod-loader-", 0) == 0) modLoaderFound = true;
    }
    classpath += L";" + packageRoot + L"\\app";
    LOG("[jvm] explicit classpath jars=%lu chars=%lu modLoader=%s",
        (unsigned long)jars.size(), (unsigned long)classpath.size(),
        modLoaderFound ? "FOUND" : "MISSING");
    return classpath;
}

static HMODULE loadPackagedDependency(const std::wstring& packageRoot,
                                      const std::wstring& rel, const char* tag) {
    LOG("[dll] LoadPackagedLibrary(%s relative: %ls)", tag, rel.c_str());
    HMODULE dll = ::LoadPackagedLibrary(rel.c_str(), 0);
    if (!dll) {
        LOG("[dll] %s relative FAILED gle=%lu line=%d", tag, ::GetLastError(), __LINE__);
        const std::wstring abs = packageRoot + L"\\" + rel;
        LOG("[dll] LoadPackagedLibrary(%s absolute: %ls)", tag, abs.c_str());
        dll = ::LoadPackagedLibrary(abs.c_str(), 0);
        if (!dll) {
            LOG("[dll] %s absolute FAILED gle=%lu line=%d", tag, ::GetLastError(), __LINE__);
            return nullptr;
        }
    }
    LOG("[dll] %s loaded OK", tag);
    return dll;
}

static void appendResult(const std::wstring& localState, const std::string& text) {
    const std::wstring path = localState + L"\\scuwpp-gl-result.txt";
    const HANDLE file = ::CreateFile2(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, OPEN_ALWAYS, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        LOGERR("[jni] CreateFile2(scuwpp-gl-result.txt append)");
        return;
    }
    LARGE_INTEGER end{};
    if (!::SetFilePointerEx(file, end, nullptr, FILE_END)) LOGERR("[jni] SetFilePointerEx(result end)");
    DWORD written = 0;
    const BOOL ok = ::WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    if (!ok || written != text.size()) LOGERR("[jni] WriteFile(result append)");
    ::FlushFileBuffers(file);
    ::CloseHandle(file);
}

bool runJava(const std::wstring& packageRoot, const std::wstring& localState, bool* engineResult) {
    if (engineResult) *engineResult = false;
    // --- Diagnostics: is the file there? What else is in the package? ---
    const std::wstring jvmRel = L"jre\\bin\\server\\jvm.dll";
    const std::wstring jvmAbs = packageRoot + L"\\" + jvmRel;

    LOG("[diag] packageRoot=%ls", packageRoot.c_str());
    LOG("[diag] jvmAbs=%ls", jvmAbs.c_str());
    LOG("[diag] fileExists(abs)=%d", fileExists(jvmAbs) ? 1 : 0);
    LOG("[diag] fileExists(jre\\bin\\msvcp140.dll)=%d",
        fileExists(packageRoot + L"\\jre\\bin\\msvcp140.dll") ? 1 : 0);
    LOG("[diag] fileExists(jre\\bin\\vcruntime140.dll)=%d",
        fileExists(packageRoot + L"\\jre\\bin\\vcruntime140.dll") ? 1 : 0);
    LOG("[diag] fileExists(root\\msvcp140.dll)=%d",
        fileExists(packageRoot + L"\\msvcp140.dll") ? 1 : 0);
    LOG("[diag] fileExists(root\\vcruntime140.dll)=%d",
        fileExists(packageRoot + L"\\vcruntime140.dll") ? 1 : 0);
    LOG("[diag] fileExists(root\\vcruntime140_1.dll)=%d",
        fileExists(packageRoot + L"\\vcruntime140_1.dll") ? 1 : 0);
    listDir(packageRoot, "root");
    listDir(packageRoot + L"\\jre\\bin", "jre/bin");
    listDir(packageRoot + L"\\jre\\bin\\server", "jre/bin/server");

    loadPackagedDependency(packageRoot, L"vcruntime140.dll", "VCRUNTIME140");
    loadPackagedDependency(packageRoot, L"vcruntime140_1.dll", "VCRUNTIME140_1");
    loadPackagedDependency(packageRoot, L"msvcp140.dll", "MSVCP140");
    HMODULE jvmDll = loadPackagedDependency(packageRoot, jvmRel, "jvm.dll");
    if (!jvmDll) {
        LOG("[jvm] All jvm.dll load attempts failed. Likely causes:");
        LOG("[jvm]   - jvm.dll depends on VCRUNTIME140.dll / VCRUNTIME140_1.dll");
        LOG("[jvm]   - jvm.dll depends on POWRPROF.dll / USER32.dll");
        LOG("[jvm]   - KERNEL32.dll import rerouting");
        return false;
    }
    LOG("[jvm] jvm.dll loaded OK");

    const CreateJavaVM_t createJavaVM =
        (CreateJavaVM_t)::GetProcAddress(jvmDll, "JNI_CreateJavaVM");
    if (!createJavaVM) {
        LOGERR("[jvm] GetProcAddress(JNI_CreateJavaVM)");
        return false;
    }

    const std::string optHome = "-Djava.home=" + utf16ToUtf8(packageRoot + L"\\jre");
    const std::wstring explicitClasspath = buildExplicitClasspath(packageRoot);
    if (explicitClasspath.empty()) {
        LOG("[jvm] Cannot create explicit runtime classpath");
        return false;
    }
    const std::string optClasspath = "-Djava.class.path=" + utf16ToUtf8(explicitClasspath);
    const std::string optJitLog = "-Xlog:jit+compilation=info:file=" + utf16ToUtf8(localState + L"\\jit.log");
    const std::string optUserDir = "-Duser.dir=" + utf16ToUtf8(localState);
    const std::string optLogDir = "-Dscuwpp.logDir=" + utf16ToUtf8(localState);
    const std::string optLogConfig = "-Dlog4j2.configurationFile=scuwpp-log4j2.xml";

    JavaVMOption options[] = {
        {(char*)"-Xmx2G", nullptr},
        {(char*)"-Xms64m", nullptr},
        {(char*)optHome.c_str(), nullptr},
        {(char*)optClasspath.c_str(), nullptr},
        {(char*)optJitLog.c_str(), nullptr},
        {(char*)optUserDir.c_str(), nullptr},
        {(char*)optLogDir.c_str(), nullptr},
        {(char*)optLogConfig.c_str(), nullptr},
        {(char*)"-Dscuwpp.headless=true", nullptr},
        {(char*)"-Dlog4j.skipJansi=true", nullptr},
        {(char*)"--add-opens=java.base/java.util=ALL-UNNAMED", nullptr},
        {(char*)"--enable-native-access=ALL-UNNAMED", nullptr},
        {(char*)"-ea", nullptr},
    };
    for (const auto& o : options) {
        LOG("[jvm] option: %s", (const char*)o.optionString);
    }

    JavaVMInitArgs args{};
    args.version = JNI_VERSION_10;
    args.nOptions = (jint)(sizeof(options) / sizeof(options[0]));
    args.options = options;
    args.ignoreUnrecognized = JNI_FALSE;

    JavaVM* jvm = nullptr;
    JNIEnv* env = nullptr;
    LOG("[jvm] JNI_CreateJavaVM");
    const jint rc = createJavaVM(&jvm, (void**)&env, &args);
    if (rc != JNI_OK) {
        LOG("[jvm] JNI_CreateJavaVM FAILED rc=%d (0=ok, -1 mem, -2 version, -3 thread, -4 vm)", (int)rc);
        return false;
    }
    LOG("[jvm] VM up. JNI version reported: 0x%08X", (unsigned)env->GetVersion());

    const std::string localStateUtf8 = utf16ToUtf8(localState);
    const bool jitOk = invokeJavaMain(env, "spike/JitTest", "spike.JitTest.main", localStateUtf8);
    const bool engineOk = invokeJavaMain(env, "scuwpp/EngineSmoke", "scuwpp.EngineSmoke.main", localStateUtf8);
    if (engineResult) *engineResult = engineOk;
    LOG("[jvm] workload results: jit=%s engine=%s", jitOk ? "PASS" : "FAIL", engineOk ? "PASS" : "FAIL");

    LOG("[jvm] DestroyJavaVM");
    jvm->DestroyJavaVM();
    return jitOk;
}

bool runJavaSdlSmoke(const std::wstring& packageRoot, const std::wstring& localState) {
    appendResult(localState, "SCUWPP-SDL-HOST-START\n");
    appendResult(localState, "SCUWPP-SDL-HOST-FIRST-APPEND-RETURNED\n");
    const std::wstring openAlLogPath = localState + L"\\openal-soft.log";
    ::SetLastError(ERROR_SUCCESS);
    const BOOL openAlLogDeleted = ::DeleteFileW(openAlLogPath.c_str());
    const DWORD openAlLogDeleteError = ::GetLastError();
    appendResult(localState, std::string("SCUWPP-OPENAL-LOG-CLEAR=") +
        (openAlLogDeleted || openAlLogDeleteError == ERROR_FILE_NOT_FOUND ? "PASS" : "FAIL") +
        " gle=" + std::to_string(openAlLogDeleteError) + "\n");
    const int crtLogLevel = ::_wputenv_s(L"ALSOFT_LOGLEVEL", L"4");
    const int crtDrivers = ::_wputenv_s(L"ALSOFT_DRIVERS", L"wasapi");
    const int crtLogFile = ::_wputenv_s(L"ALSOFT_LOGFILE", openAlLogPath.c_str());
    const BOOL winLogLevel = ::SetEnvironmentVariableW(L"ALSOFT_LOGLEVEL", L"4");
    const BOOL winDrivers = ::SetEnvironmentVariableW(L"ALSOFT_DRIVERS", L"wasapi");
    const BOOL winLogFile = ::SetEnvironmentVariableW(L"ALSOFT_LOGFILE", openAlLogPath.c_str());
    const bool crtEnvOk = crtLogLevel == 0 && crtDrivers == 0 && crtLogFile == 0;
    const bool winEnvOk = winLogLevel && winDrivers && winLogFile;
    appendResult(localState, std::string("SCUWPP-OPENAL-ENV CRT=") + (crtEnvOk ? "PASS" : "FAIL") +
        " WIN32=" + (winEnvOk ? "PASS" : "FAIL") + " DRIVERS=wasapi LOG=" + utf16ToUtf8(openAlLogPath) + "\n");
    const auto loadStep = [&](const std::wstring& rel, const char* tag) {
        appendResult(localState, std::string("SCUWPP-SDL-HOST-LOAD-BEGIN ") + tag + "\n");
        HMODULE module = loadPackagedDependency(packageRoot, rel, tag);
        const DWORD error = ::GetLastError();
        appendResult(localState, std::string("SCUWPP-SDL-HOST-LOAD-END ") + tag +
            (module ? " PASS" : " FAIL") + " gle=" + std::to_string(error) + "\n");
        return module;
    };
    loadStep(L"vcruntime140.dll", "VCRUNTIME140");
    loadStep(L"vcruntime140_1.dll", "VCRUNTIME140_1");
    loadStep(L"msvcp140.dll", "MSVCP140");
    const HMODULE atomicWaitDll = loadStep(L"msvcp140_atomic_wait.dll", "MSVCP140_ATOMIC_WAIT");
    appendResult(localState, std::string("MSVCP140_ATOMIC_WAIT_NATIVE_LOAD=") + (atomicWaitDll ? "PASS" : "FAIL") + "\n");
    HMODULE jvmDll = loadStep(L"jre\\bin\\server\\jvm.dll", "jvm.dll");
    if (!jvmDll) {
        appendResult(localState, "SCUWPP-SDL-HOST-FAIL jvm.dll\nSCUWPP-GL-END\n");
        return false;
    }

    const HMODULE lwjglDll = loadStep(L"lwjgl.dll", "lwjgl.dll");
    appendResult(localState, std::string("LWJGL_NATIVE_LOAD=") + (lwjglDll ? "PASS" : "FAIL") + "\n");
    const HMODULE openglDll = loadStep(L"lwjgl_opengl.dll", "lwjgl_opengl.dll");
    appendResult(localState, std::string("LWJGL_OPENGL_NATIVE_LOAD=") + (openglDll ? "PASS" : "FAIL") + "\n");
    const HMODULE mimallocDll = loadStep(L"mimalloc.dll", "mimalloc.dll");
    appendResult(localState, std::string("MIMALLOC_NATIVE_LOAD=") + (mimallocDll ? "PASS" : "FAIL") + "\n");
    const HMODULE stbDll = loadStep(L"lwjgl_stb.dll", "lwjgl_stb.dll");
    appendResult(localState, std::string("LWJGL_STB_NATIVE_LOAD=") + (stbDll ? "PASS" : "FAIL") + "\n");
    const HMODULE opusDll = loadStep(L"opus.dll", "opus.dll");
    appendResult(localState, std::string("OPUS_NATIVE_LOAD=") + (opusDll ? "PASS" : "FAIL") + "\n");
    const HMODULE openAlDll = loadStep(L"OpenAL.dll", "OpenAL.dll");
    appendResult(localState, std::string("OPENAL_NATIVE_LOAD=") + (openAlDll ? "PASS" : "FAIL") + "\n");

    appendResult(localState, "SCUWPP-SDL-HOST-GETPROC-BEGIN\n");
    const CreateJavaVM_t createJavaVM = (CreateJavaVM_t)::GetProcAddress(jvmDll, "JNI_CreateJavaVM");
    appendResult(localState, "SCUWPP-SDL-HOST-GETPROC-END\n");
    if (!createJavaVM) {
        appendResult(localState, "SCUWPP-SDL-HOST-FAIL JNI_CreateJavaVM missing\nSCUWPP-GL-END\n");
        return false;
    }

    const std::string optHome = "-Djava.home=" + utf16ToUtf8(packageRoot + L"\\jre");
    const std::wstring explicitClasspath = buildExplicitClasspath(packageRoot);
    if (explicitClasspath.empty()) {
        appendResult(localState, "SCUWPP-SDL-HOST-FAIL classpath\nSCUWPP-GL-END\n");
        return false;
    }
    const std::string optClasspath = "-Djava.class.path=" + utf16ToUtf8(explicitClasspath);
    const std::string optUserDir = "-Duser.dir=" + utf16ToUtf8(localState);
    const std::string optJavaLibraryPath = "-Djava.library.path=" + utf16ToUtf8(packageRoot);
    const std::string optLwjglLibraryPath = "-Dorg.lwjgl.librarypath=" + utf16ToUtf8(packageRoot);
    JavaVMOption options[] = {
        {(char*)"-Xmx2G", nullptr},
        {(char*)"-Xms64m", nullptr},
        {(char*)optHome.c_str(), nullptr},
        {(char*)optClasspath.c_str(), nullptr},
        {(char*)optUserDir.c_str(), nullptr},
        {(char*)optJavaLibraryPath.c_str(), nullptr},
        {(char*)optLwjglLibraryPath.c_str(), nullptr},
        {(char*)"-Dorg.lwjgl.util.DebugLoader=true", nullptr},
        {(char*)"-Dorg.lwjgl.util.Debug=true", nullptr},
        {(char*)"--add-opens=java.base/java.util=ALL-UNNAMED", nullptr},
        {(char*)"--enable-native-access=ALL-UNNAMED", nullptr},
        {(char*)"-ea", nullptr},
    };
    JavaVMInitArgs args{};
    args.version = JNI_VERSION_10;
    args.nOptions = (jint)(sizeof(options) / sizeof(options[0]));
    args.options = options;
    args.ignoreUnrecognized = JNI_FALSE;

    const auto currentDirectory = [&]() {
        std::wstring value(32768, L'\0');
        const DWORD length = ::GetCurrentDirectoryW(static_cast<DWORD>(value.size()), value.data());
        value.resize(length);
        return value;
    };
    const std::wstring previousCwd = currentDirectory();
    if (!::SetCurrentDirectoryW(localState.c_str())) {
        appendResult(localState, "SCUWPP-SDL-HOST-FAIL SetCurrentDirectoryW gle=" + std::to_string(::GetLastError()) + "\nSCUWPP-GL-END\n");
        return false;
    }
    appendResult(localState, "SCUWPP-SDL-HOST-CWD-SET=PASS previous=" + utf16ToUtf8(previousCwd) + " current=" + utf16ToUtf8(currentDirectory()) + "\n");

    JavaVM* jvm = nullptr;
    JNIEnv* env = nullptr;
    appendResult(localState, "SCUWPP-SDL-HOST-VM-BEGIN\n");
    const jint rc = createJavaVM(&jvm, (void**)&env, &args);
    appendResult(localState, "SCUWPP-SDL-HOST-VM-END rc=" + std::to_string(rc) + "\n");
    if (rc != JNI_OK) {
        appendResult(localState, "SCUWPP-SDL-HOST-FAIL JNI_CreateJavaVM rc=" + std::to_string(rc) + "\nSCUWPP-GL-END\n");
        return false;
    }

    appendResult(localState, "SCUWPP-SDL-HOST-INVOKE-BEGIN\n");
    const bool smokeOk = invokeJavaMain(env, "scuwpp/EngineSdlSmoke", "scuwpp.EngineSdlSmoke.main", utf16ToUtf8(localState));
    appendResult(localState, "SCUWPP-SDL-HOST-INVOKE-END\n");
    appendResult(localState, std::string("SCUWPP-SDL-HOST-") + (smokeOk ? "PASS" : "FAIL") + "\n");
    jvm->DestroyJavaVM();
    appendResult(localState, "SCUWPP-GL-END\n");
    return smokeOk;
}

} // namespace Spike1
