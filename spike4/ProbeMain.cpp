#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

#include <winsock2.h>
#include <windows.h>
#include <roapi.h>
#include <winrt/Windows.Storage.h>

#include <cstdio>
#include <string>

#include "GlProbe.h"
#include "Logger.h"

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const HRESULT hr = ::RoInitialize(RO_INIT_MULTITHREADED);
    Log::init();
    LOG("=== SCUWPP Spike 4 GL start: non-XAML SDL3 + Mesa WGL probe ===");
    LOG("[app] RoInitialize hr=0x%08lX", static_cast<unsigned long>(hr));
    try {
        const std::wstring path = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path()) + L"\\stderr.log";
        FILE* redirected = nullptr;
        const errno_t error = _wfreopen_s(&redirected, path.c_str(), L"w", stderr);
        if (error == 0) {
            setvbuf(stderr, nullptr, _IONBF, 0);
            LOG("[app] stderr redirected to LocalState\\stderr.log (unbuffered)");
        } else {
            LOG("[app] stderr redirect failed errno=%d", static_cast<int>(error));
        }
    } catch (const winrt::hresult_error& e) {
        LOG("[app] stderr redirect LocalFolder failed hr=0x%08lX", static_cast<unsigned long>(e.code().value));
    }
    const int rc = ::SDL_RunApp(0, nullptr, &runGlProbe, nullptr);
    LOG("=== SCUWPP Spike 4 GL SDL_RunApp returned rc=%d ===", rc);
    if (SUCCEEDED(hr)) ::RoUninitialize();
    return rc;
}
