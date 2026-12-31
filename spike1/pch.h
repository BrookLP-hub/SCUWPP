#pragma once

// windows.h first, the way a VS project writes it; build.sh force-includes
// include/msvc-compat.h ahead of this. WIN32_LEAN_AND_MEAN drops objbase.h
// and with it unknwn.h, which winrt/base.h static_asserts exists - include
// it by hand.
//
// winsock2.h must come before windows.h or everything redefines sockaddr;
// the log sidecar listens on TCP 9001.
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <unknwn.h>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/base.h>
