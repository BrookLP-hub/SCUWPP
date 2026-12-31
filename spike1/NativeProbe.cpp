#include "pch.h"
#include "NativeProbe.h"
#include "Logger.h"

#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <windows.ui.xaml.media.dxinterop.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace {

using winrt::com_ptr;
using winrt::Windows::Gaming::Input::Gamepad;
using winrt::Windows::Gaming::Input::GamepadReading;
using winrt::Windows::UI::Xaml::Controls::SwapChainPanel;
using winrt::Windows::UI::Xaml::Media::CompositionTarget;

struct ProbeState {
    std::mutex resultMutex;
    SwapChainPanel panel{ nullptr };
    std::wstring localState;
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<IDXGIFactory2> factory;
    com_ptr<IDXGISwapChain1> swapChain;
    com_ptr<ID3D11RenderTargetView> renderTarget;
    com_ptr<ISwapChainPanelNative> panelNative;
    winrt::event_token renderingToken{};
    winrt::event_token gamepadAddedToken{};
    UINT width = 0;
    UINT height = 0;
    uint64_t frames = 0;
    uint32_t gamepadCount = 0;
    std::string d3d = "NOT_TESTED";
    std::string input = "NOT_TESTED";
    bool renderFailed = false;
    bool ended = false;
    std::atomic<uint32_t> buttons{ 0 };
    std::atomic<int> axisX{ 0 };
    std::atomic<int> axisY{ 0 };
};

ProbeState g;

void writeResultLocked() {
    if (g.localState.empty()) return;
    std::string text = "SCUWPP-NATIVE-START\n";
    text += "D3D=" + g.d3d + "\n";
    text += "GAMEPADS=" + std::to_string(g.gamepadCount) + "\n";
    text += "INPUT=" + g.input + "\n";
    text += "FRAMES=" + std::to_string(g.frames) + "\n";
    if (g.ended) text += "SCUWPP-NATIVE-END\n";

    const std::wstring path = g.localState + L"\\scuwpp-native-result.txt";
    const HANDLE file = ::CreateFile2(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        LOGERR("[native] CreateFile2(scuwpp-native-result.txt)");
        return;
    }
    DWORD written = 0;
    const BOOL ok = ::WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    if (!ok || written != text.size()) LOGERR("[native] WriteFile(scuwpp-native-result.txt)");
    ::FlushFileBuffers(file);
    ::CloseHandle(file);
}

void setD3DStatus(std::string status) {
    std::lock_guard<std::mutex> lock(g.resultMutex);
    g.d3d = std::move(status);
    writeResultLocked();
}

void ensureSwapChain() {
    const UINT width = static_cast<UINT>(std::max(1.0, g.panel.ActualWidth()));
    const UINT height = static_cast<UINT>(std::max(1.0, g.panel.ActualHeight()));
    if (g.swapChain && width == g.width && height == g.height) return;

    g.renderTarget = nullptr;
    g.swapChain = nullptr;
    g.width = width;
    g.height = height;

    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = width;
    desc.Height = height;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    winrt::check_hresult(g.factory->CreateSwapChainForComposition(g.device.get(), &desc, nullptr, g.swapChain.put()));
    winrt::check_hresult(g.panelNative->SetSwapChain(g.swapChain.get()));

    com_ptr<ID3D11Texture2D> backBuffer;
    winrt::check_hresult(g.swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), backBuffer.put_void()));
    winrt::check_hresult(g.device->CreateRenderTargetView(backBuffer.get(), nullptr, g.renderTarget.put()));
    LOG("[d3d] swap chain ready: %lux%u", static_cast<unsigned long>(width), static_cast<unsigned long>(height));
}

void renderFrame() {
    if (g.renderFailed) return;
    try {
        ensureSwapChain();
        const int x = g.axisX.load();
        const int y = g.axisY.load();
        const uint32_t buttons = g.buttons.load();
        const float color[4] = {
            0.08f + 0.55f * static_cast<float>(x + 32767) / 65534.0f,
            buttons ? 0.65f : 0.18f + 0.35f * static_cast<float>(y + 32767) / 65534.0f,
            buttons ? 0.20f : 0.55f,
            1.0f
        };
        g.context->ClearRenderTargetView(g.renderTarget.get(), color);
        winrt::check_hresult(g.swapChain->Present(1, 0));

        bool first = false;
        uint64_t frames = 0;
        {
            std::lock_guard<std::mutex> lock(g.resultMutex);
            ++g.frames;
            frames = g.frames;
            if (frames == 1) {
                g.d3d = "PASS";
                first = true;
                writeResultLocked();
            }
        }
        if (first) LOG("[d3d] first frame presented: PASS (presentation only; visual output not yet verified)");
        if (frames == 60) LOG("[d3d] 60 frames presented");
    } catch (winrt::hresult_error const& e) {
        g.renderFailed = true;
        LOG("[d3d] render FAILED hr=0x%08lX line=%d", static_cast<unsigned long>(e.code().value), __LINE__);
        setD3DStatus("FAIL");
    } catch (std::exception const& e) {
        g.renderFailed = true;
        LOG("[d3d] render FAILED: %s", e.what());
        setD3DStatus("FAIL");
    }
}

void updateGamepadCount(uint32_t count) {
    std::lock_guard<std::mutex> lock(g.resultMutex);
    if (g.gamepadCount == count) return;
    g.gamepadCount = count;
    if (count == 0) g.input = "NOT_TESTED";
    else if (g.input == "NOT_TESTED") g.input = "CONNECTED";
    writeResultLocked();
}

}

namespace NativeProbe {

void initialize(SwapChainPanel const& panel, std::wstring const& localState) {
    g.panel = panel;
    g.localState = localState;
    {
        std::lock_guard<std::mutex> lock(g.resultMutex);
        writeResultLocked();
    }

    try {
        g.gamepadAddedToken = Gamepad::GamepadAdded([](auto&&, auto&&) {
            LOG("[input] GamepadAdded event");
        });
        LOG("[input] GamepadAdded handler registered");
    } catch (winrt::hresult_error const& e) {
        LOG("[input] GamepadAdded registration FAILED hr=0x%08lX", static_cast<unsigned long>(e.code().value));
        std::lock_guard<std::mutex> lock(g.resultMutex);
        g.input = "FAIL";
        writeResultLocked();
    }

    try {
        LOG("[d3d] creating hardware device");
        constexpr D3D_FEATURE_LEVEL levels[] = {
            D3D_FEATURE_LEVEL_11_1,
            D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_10_1,
            D3D_FEATURE_LEVEL_10_0
        };
        D3D_FEATURE_LEVEL selected{};
        winrt::check_hresult(::D3D11CreateDevice(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            levels,
            static_cast<UINT>(std::size(levels)),
            D3D11_SDK_VERSION,
            g.device.put(),
            &selected,
            g.context.put()));
        LOG("[d3d] device ready: feature level 0x%04x", static_cast<unsigned>(selected));

        com_ptr<IDXGIDevice> dxgiDevice;
        winrt::check_hresult(g.device->QueryInterface(__uuidof(IDXGIDevice), dxgiDevice.put_void()));
        com_ptr<IDXGIAdapter> adapter;
        winrt::check_hresult(dxgiDevice->GetAdapter(adapter.put()));
        winrt::check_hresult(adapter->GetParent(__uuidof(IDXGIFactory2), g.factory.put_void()));

        auto inspectable = reinterpret_cast<::IUnknown*>(winrt::get_abi(g.panel));
        winrt::check_hresult(inspectable->QueryInterface(__uuidof(ISwapChainPanelNative), g.panelNative.put_void()));

        g.renderingToken = CompositionTarget::Rendering([](auto&&, auto&&) {
            renderFrame();
        });
        LOG("[d3d] SwapChainPanel and rendering callback initialized");
    } catch (winrt::hresult_error const& e) {
        LOG("[native] initialize FAILED hr=0x%08lX line=%d", static_cast<unsigned long>(e.code().value), __LINE__);
        setD3DStatus("FAIL");
    } catch (std::exception const& e) {
        LOG("[native] initialize FAILED: %s", e.what());
        setD3DStatus("FAIL");
    }
}

void runGamepadProbe() {
    bool havePrevious = false;
    uint32_t previousButtons = 0;
    int previousX = 0;
    int previousY = 0;
    int previousRightX = 0;
    int previousRightY = 0;
    float previousLeftTrigger = -1.0f;
    float previousRightTrigger = -1.0f;

    try {
        for (int iteration = 0; iteration < 800; ++iteration) {
            const auto pads = Gamepad::Gamepads();
            const uint32_t count = pads.Size();
            updateGamepadCount(count);
            if (count != 0) {
                const GamepadReading reading = pads.GetAt(0).GetCurrentReading();
                const uint32_t buttons = static_cast<uint32_t>(reading.Buttons);
                const int x = static_cast<int>(reading.LeftThumbstickX * 32767.0f);
                const int y = static_cast<int>(reading.LeftThumbstickY * 32767.0f);
                const int rightX = static_cast<int>(reading.RightThumbstickX * 32767.0f);
                const int rightY = static_cast<int>(reading.RightThumbstickY * 32767.0f);
                const float leftTrigger = static_cast<float>(reading.LeftTrigger);
                const float rightTrigger = static_cast<float>(reading.RightTrigger);
                g.buttons.store(buttons);
                g.axisX.store(x);
                g.axisY.store(y);

                const bool changed = !havePrevious || buttons != previousButtons || x != previousX || y != previousY ||
                    rightX != previousRightX || rightY != previousRightY ||
                    leftTrigger != previousLeftTrigger || rightTrigger != previousRightTrigger;
                if (changed) {
                    LOG("[input] buttons=0x%08lX left=(%d,%d) right=(%d,%d) triggers=(%.3f,%.3f)",
                        static_cast<unsigned long>(buttons), x, y, rightX, rightY, leftTrigger, rightTrigger);
                    std::lock_guard<std::mutex> lock(g.resultMutex);
                    g.input = havePrevious ? "PASS" : "CONNECTED";
                    writeResultLocked();
                }
                havePrevious = true;
                previousButtons = buttons;
                previousX = x;
                previousY = y;
                previousRightX = rightX;
                previousRightY = rightY;
                previousLeftTrigger = leftTrigger;
                previousRightTrigger = rightTrigger;
            } else {
                havePrevious = false;
                g.buttons.store(0);
                g.axisX.store(0);
                g.axisY.store(0);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } catch (winrt::hresult_error const& e) {
        LOG("[input] polling FAILED hr=0x%08lX line=%d", static_cast<unsigned long>(e.code().value), __LINE__);
        std::lock_guard<std::mutex> lock(g.resultMutex);
        g.input = "FAIL";
    } catch (std::exception const& e) {
        LOG("[input] polling FAILED: %s", e.what());
        std::lock_guard<std::mutex> lock(g.resultMutex);
        g.input = "FAIL";
    }

    std::lock_guard<std::mutex> lock(g.resultMutex);
    g.ended = true;
    writeResultLocked();
    LOG("=== SCUWPP Spike 3 end: d3d=%s input=%s gamepads=%lu frames=%llu (native probe; not engine rendering) ===",
        g.d3d.c_str(), g.input.c_str(), static_cast<unsigned long>(g.gamepadCount),
        static_cast<unsigned long long>(g.frames));
}

}
