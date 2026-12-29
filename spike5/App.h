#pragma once

#include "scuwpp.App.g.h"
#include "pch.h"

namespace winrt::scuwpp::implementation {

struct App : AppT<App> {
    App();
    void OnLaunched(winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs const&);
};

}

namespace winrt::scuwpp::factory_implementation {

struct App : AppT<App, implementation::App> {};

}
