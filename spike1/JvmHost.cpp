#include "pch.h"
#include "JvmHost.h"
#include "Logger.h"

#include <jni/jni.h>
#include <algorithm>
#include <cstring>
#include <cwchar>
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

static bool copyJreDirectory(const std::wstring& source, const std::wstring& target,
                             int& files, unsigned long long& bytes) {
    if (!::CreateDirectoryFromAppW(target.c_str(), nullptr)) {
        const DWORD error = ::GetLastError();
        if (error != ERROR_ALREADY_EXISTS) {
            LOGERR("[jre] CreateDirectoryFromAppW");
            return false;
        }
    }

    WIN32_FIND_DATAW fd{};
    HANDLE h = ::FindFirstFileExW((source + L"\\*").c_str(), FindExInfoBasic, &fd,
                                  FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) {
        LOGERR("[jre] FindFirstFileExW(copy)");
        return false;
    }

    bool ok = true;
    do {
        if (::wcscmp(fd.cFileName, L".") == 0 || ::wcscmp(fd.cFileName, L"..") == 0) continue;
        const std::wstring sourcePath = source + L"\\" + fd.cFileName;
        const std::wstring targetPath = target + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!copyJreDirectory(sourcePath, targetPath, files, bytes)) {
                ok = false;
                break;
            }
        } else {
            ::DeleteFileFromAppW(targetPath.c_str());
            if (!::CopyFile2(sourcePath.c_str(), targetPath.c_str(), nullptr)) {
                LOGERR("[jre] CopyFile2");
                ok = false;
                break;
            }
            files++;
            bytes += (static_cast<unsigned long long>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
            if (files % 32 == 0) {
                LOG("[jre] copied files=%d MB=%llu", files, bytes / 1048576);
            }
        }
    } while (ok && ::FindNextFileW(h, &fd));
    ::FindClose(h);
    return ok;
}

static std::wstring prepareJreRuntime(const std::wstring& packageRoot, const std::wstring& localState) {
    const size_t slash = packageRoot.find_last_of(L"\\/");
    const std::wstring packageId = slash == std::wstring::npos ? packageRoot : packageRoot.substr(slash + 1);
    const std::wstring localJre = localState + L"\\jre";
    const std::wstring ready = localState + L"\\jre-" + packageId + L".ready";
    if (fileExists(ready) && fileExists(localJre + L"\\lib\\modules") &&
        fileExists(localJre + L"\\conf\\security\\java.security")) {
        LOG("[jre] reusing writable runtime: %ls", localJre.c_str());
        return localJre;
    }

    LOG("[jre] copying writable runtime from package to LocalState");
    int files = 0;
    unsigned long long bytes = 0;
    if (!copyJreDirectory(packageRoot + L"\\jre", localJre, files, bytes)) {
        LOG("[jre] runtime copy failed");
        return {};
    }

    const HANDLE readyFile = ::CreateFile2(ready.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                                           CREATE_ALWAYS, nullptr);
    if (readyFile == INVALID_HANDLE_VALUE) {
        LOGERR("[jre] CreateFile2(ready marker)");
        return {};
    }
    ::CloseHandle(readyFile);
    LOG("[jre] writable runtime ready files=%d MB=%llu path=%ls",
        files, bytes / 1048576, localJre.c_str());
    return localJre;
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

    const std::wstring runtimeJre = prepareJreRuntime(packageRoot, localState);
    if (runtimeJre.empty()) {
        LOG("[jvm] Writable JRE runtime is unavailable");
        return false;
    }
    const std::string optHome = "-Djava.home=" + utf16ToUtf8(runtimeJre);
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

} // namespace Spike1
