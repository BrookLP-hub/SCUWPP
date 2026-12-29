#pragma once

#include <string>
#include <winrt/Windows.UI.Xaml.Controls.h>

namespace NativeProbe {

void initialize(
    winrt::Windows::UI::Xaml::Controls::SwapChainPanel const& panel,
    std::wstring const& localState);
void runGamepadProbe();

}
