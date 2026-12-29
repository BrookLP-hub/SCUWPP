#include "pch.h"

#include "App.h"
#include "JvmHost.h"
#include "Logger.h"
#include "NativeProbe.h"

#include <thread>

using namespace winrt;
using namespace winrt::Windows::UI::Xaml;

namespace {

std::string narrow(const std::wstring& w) {
    const int n = ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(n > 0 ? n - 1 : 0), '\0');
    if (n > 0) ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

void logMemory() {
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (::GlobalMemoryStatusEx(&ms)) {
        Log::hex("[mem] dwMemoryLoad(%)", ms.dwMemoryLoad);
        Log::hex("[mem] ullTotalPhys(MB)", (unsigned long)(ms.ullTotalPhys / (1024 * 1024)));
        Log::hex("[mem] ullAvailPhys(MB)", (unsigned long)(ms.ullAvailPhys / (1024 * 1024)));
    } else {
        LOGERR("[mem] GlobalMemoryStatusEx");
    }
}

void runSpike(const std::wstring& pkgRoot, const std::wstring& localState) {
    LOG("=== SCUWPP Spike 2 start: JIT plus real engine headless bootstrap ===");
    std::thread(NativeProbe::runGamepadProbe).detach();
    logMemory();

    LOG("[wx] running code-generation / W^X probe");
    const bool wxOk = Spike1::probeCodeGeneration();
    LOG("[wx] probe result: %s", wxOk ? "PASS" : "FAIL");

    bool engineOk = false;
    const bool javaOk = Spike1::runJava(pkgRoot, localState, &engineOk);

    LOG("=== SCUWPP Spike 1 end: wx=%s java=%s ===",
        wxOk ? "PASS" : "FAIL", javaOk ? "PASS" : "FAIL");
    LOG("=== SCUWPP Spike 2 end: wx=%s jit=%s engine=%s (headless; no rendering/audio/input claim) ===",
        wxOk ? "PASS" : "FAIL", javaOk ? "PASS" : "FAIL", engineOk ? "PASS" : "FAIL");
}

} // namespace

namespace winrt::scuwpp::implementation {

App::App() = default;

void App::OnLaunched(
    winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs const&) {
    // Activation satisfied before any heavy work: window first, then a
    // background thread does the JIT/JVM probe. The Xbox activation
    // watchdog kills apps that block activation.
    auto window = Window::Current();
    winrt::Windows::UI::Xaml::Controls::SwapChainPanel panel;
    window.Content(panel);
    window.Activate();

    std::wstring pkgRoot, localState;
    try {
        pkgRoot = std::wstring(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path());
        LOG("[fs] package root: %s", narrow(pkgRoot).c_str());
        localState = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
        LOG("[fs] localState: %s", narrow(localState).c_str());
    } catch (winrt::hresult_error& e) {
        LOG("[fs] WinRT path query threw hr=0x%08lX", (unsigned long)e.code().value);
    }

    NativeProbe::initialize(panel, localState);
    std::thread([pkgRoot, localState]() { runSpike(pkgRoot, localState); }).detach();
}

} // namespace winrt::scuwpp::implementation

// The OS starts this executable and XAML calls back into App.
//
// init_apartment() - the multi-threaded default - before Application::Start,
// and it is not optional: XAML requires the first access to the Application
// object to come from the MTA. Without it the factory call inside Start
// throws, and the activation manager reports only 0x8027025B.
int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    winrt::init_apartment();
    Log::init();
    LOG("[app] wWinMain - Application::Start next");
    Application::Start([](auto&&) { winrt::make<winrt::scuwpp::implementation::App>(); });
    LOG("[app] wWinMain - Application::Start returned");
    return 0;
}
