#include "pch.h"

#include "App.h"
#include "AudioProbe.h"
#include "Logger.h"

#include <thread>

using namespace winrt;
using namespace winrt::Windows::UI::Xaml;

namespace winrt::scuwpp::implementation {

App::App() = default;

void App::OnLaunched(winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs const&) {
    auto window = Window::Current();
    winrt::Windows::UI::Xaml::Controls::TextBlock text;
    text.Text(L"SCUWPP OpenAL WASAPI probe - see LocalState logs and listen for a 440 Hz tone");
    text.TextWrapping(winrt::Windows::UI::Xaml::TextWrapping::Wrap);
    text.Margin(winrt::Windows::UI::Xaml::Thickness{ 24.0 });
    window.Content(text);
    window.Activate();

    std::wstring localState;
    try {
        localState = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
        LOG("[audio] localState prepared");
    } catch (const winrt::hresult_error& e) {
        LOG("[audio] LocalFolder query FAILED hr=0x%08lX", static_cast<unsigned long>(e.code().value));
    }
    LOG("[audio] UI thread id=%lu", ::GetCurrentThreadId());
    std::thread([localState]() {
        LOG("[audio] worker thread id=%lu", ::GetCurrentThreadId());
        runAudioProbe(localState);
    }).detach();
}

}

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    winrt::init_apartment();
    Log::init();
    LOG("=== SCUWPP Spike 5 audio start: isolated OpenAL Soft WASAPI probe ===");
    Application::Start([](auto&&) { winrt::make<winrt::scuwpp::implementation::App>(); });
    LOG("=== SCUWPP Spike 5 audio Application::Start returned ===");
    return 0;
}
