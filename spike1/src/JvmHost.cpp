#include "JvmHost.h"
#include "Logger.h"

#include <windows.h>
#include <jni.h>
#include <cstring>
#include <string>

typedef jint(JNICALL* CreateJavaVM_t)(JavaVM**, void**, void*);
typedef jint(JNICALL* GetDefaultJavaVMInitArgs_t)(void*);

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
    ::VirtualFreeFromApp(page, 0, MEM_RELEASE);
    return false;
  }

  typedef long(*ProbeFn)();
  const long r = ((ProbeFn)page)();
  LOG("[wx] executed generated code, result=0x%lX (%s)", r, r == 0x1337 ? "OK" : "BAD");

  DWORD old2 = 0;
  ::VirtualProtectFromApp(page, 4096, PAGE_READWRITE, &old2);
  ::VirtualFreeFromApp(page, 0, MEM_RELEASE);
  LOG("[wx] freed");
  return r == 0x1337;
}

// ---------------------------------------------------------------------------
// JNI bootstrap
// ---------------------------------------------------------------------------
static std::wstring toW(const char* s) {
  const int n = ::MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  std::wstring w((size_t)n - 1, L'\0');
  ::MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
  return w;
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

static std::wstring utf8ToUtf16(JNIEnv* env, jstring s) {
  const char* cs = env->GetStringUTFChars(s, nullptr);
  std::wstring w = toW(cs ? cs : "");
  if (cs) env->ReleaseStringUTFChars(s, cs);
  return w;
}

static std::string toUtf8(const std::wstring& w) {
  const int n = ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
  std::string s((size_t)n - 1, '\0');
  ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
  return s;
}

bool runJava(const std::wstring& packageRoot, const std::wstring& localState) {
  LOG("[jvm] LoadPackagedLibrary(jre\\bin\\server\\jvm.dll)");
  HMODULE jvmDll = ::LoadPackagedLibrary(L"jre\\bin\\server\\jvm.dll", 0);
  if (!jvmDll) {
    LOGERR("[jvm] LoadPackagedLibrary");
    return false;
  }

  const CreateJavaVM_t createJavaVM =
      (CreateJavaVM_t)::GetProcAddress(jvmDll, "JNI_CreateJavaVM");
  if (!createJavaVM) {
    LOGERR("[jvm] GetProcAddress(JNI_CreateJavaVM)");
    return false;
  }

  std::wstring jitLog = localState + L"\\jit.log";
  std::wstring classpath = packageRoot + L"\\app";

  std::string optClasspath = "-Djava.class.path=" + toUtf8(classpath);
  std::string optJitLog = "-Xlog:jit+compilation=info:file=" + toUtf8(jitLog);
  std::string optHome = "-Djava.home=" + toUtf8(packageRoot + L"\\jre");

  JavaVMOption options[] = {
      {(char*)"-Xmx512m", nullptr},
      {(char*)"-Xms64m", nullptr},
      {(char*)optHome.c_str(), nullptr},
      {(char*)optClasspath.c_str(), nullptr},
      {(char*)optJitLog.c_str(), nullptr},
      {(char*)"-Dsun.stdout.encoding=UTF-8", nullptr},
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
    LOG("[jvm] JNI_CreateJavaVM FAILED rc=%d (JNI_OK=0, -1 mem, -2 version, -3 thread, -4 vm)", (int)rc);
    return false;
  }
  LOG("[jvm] VM up. JNI version reported: 0x%08X", (unsigned)env->GetVersion());

  bool ok = false;
  jclass cls = env->FindClass("spike/JitTest");
  if (logJniException(env, "FindClass")) {
    LOG("[jvm] FindClass(spike/JitTest) failed - classpath wrong?");
  } else {
    jmethodID mainId = env->GetStaticMethodID(cls, "main", "([Ljava/lang/String;)V");
    if (logJniException(env, "GetStaticMethodID")) {
      LOG("[jvm] main([Ljava/lang/String;)V not found");
    } else {
      jclass stringCls = env->FindClass("java/lang/String");
      jobjectArray arr = env->NewObjectArray(1, stringCls, nullptr);
      env->SetObjectArrayElement(arr, 0, env->NewStringUTF(toUtf8(localState).c_str()));
      LOG("[jvm] invoking spike.JitTest.main (this forces C2 JIT on a hot method; see jit.log)");
      env->CallStaticVoidMethod(cls, mainId, arr);
      if (logJniException(env, "JitTest.main")) {
        LOG("[jvm] JitTest.main threw");
      } else {
        LOG("[jvm] JitTest.main returned cleanly");
        ok = true;
      }
    }
  }

  LOG("[jvm] DestroyJavaVM");
  jvm->DestroyJavaVM();
  return ok;
}

} // namespace Spike1
