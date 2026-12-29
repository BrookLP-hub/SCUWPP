#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

#include <winsock2.h>
#include <windows.h>
#include <roapi.h>

#include <cstdio>
#include <string>

#include "GlProbe.h"
#include "JvmHost.h"
#include "Logger.h"

static LONG WINAPI logUnhandledException(EXCEPTION_POINTERS* exception) {
    const EXCEPTION_RECORD& record = *exception->ExceptionRecord;
    LOG("[crash] unhandled exception code=0x%08lX address=%p flags=0x%08lX",
        record.ExceptionCode, record.ExceptionAddress, record.ExceptionFlags);
    return EXCEPTION_CONTINUE_SEARCH;
}

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const HRESULT hr = ::RoInitialize(RO_INIT_MULTITHREADED);
    Log::init();
    ::SetUnhandledExceptionFilter(&logUnhandledException);
    LOG("=== SCUWPP Spike 4 GL start: non-XAML SDL3 + Mesa WGL probe ===");
    LOG("[app] RoInitialize hr=0x%08lX", static_cast<unsigned long>(hr));
    std::wstring packageRoot;
    std::wstring localState;
    try {
        packageRoot = std::wstring(Windows::ApplicationModel::Package::Current->InstalledLocation->Path->Data());
        localState = std::wstring(Windows::Storage::ApplicationData::Current->LocalFolder->Path->Data());
        const std::wstring path = localState + L"\\stderr.log";
        FILE* redirected = nullptr;
        const errno_t error = _wfreopen_s(&redirected, path.c_str(), L"w", stderr);
        if (error == 0) {
            setvbuf(stderr, nullptr, _IONBF, 0);
            LOG("[app] stderr redirected to LocalState\\stderr.log (unbuffered)");
        } else {
            LOG("[app] stderr redirect failed errno=%d", static_cast<int>(error));
        }
    } catch (...) {
        LOG("[app] package/LocalFolder query or stderr redirect failed");
    }
    int exitCode = ::SDL_RunApp(0, nullptr, &runGlProbe, nullptr);
    LOG("=== SCUWPP Spike 4 GL SDL_RunApp returned rc=%d ===", exitCode);
    if (exitCode == 0) {
        if (packageRoot.empty() || localState.empty()) {
            LOG("=== SCUWPP Spike 4 Java SDL end: FAIL missing package paths ===");
            exitCode = 7;
        } else {
            LOG("=== SCUWPP Spike 4 Java SDL host begin ===");
            const bool javaOk = Spike1::runJavaSdlSmoke(packageRoot, localState);
            LOG("=== SCUWPP Spike 4 Java SDL host returned=%s ===", javaOk ? "PASS" : "FAIL");
            if (javaOk) {
                LOG("=== SCUWPP Spike 4 GL end: native-complete=PASS java-sdl=PASS ===");
            } else {
                LOG("=== SCUWPP Spike 4 Java SDL end: FAIL ===");
                exitCode = 7;
            }
        }
    }
    if (SUCCEEDED(hr)) ::RoUninitialize();
    return exitCode;
}
