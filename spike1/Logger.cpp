#include "pch.h"
#include "Logger.h"

#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <list>
#include <mutex>

namespace Log {

static HANDLE g_file = INVALID_HANDLE_VALUE;
static std::mutex g_mutex;

// --- LAN streaming: non-blocking TCP 9001, polled per log line --------------
static SOCKET g_listen = INVALID_SOCKET;
static std::list<SOCKET> g_clients;
static bool g_netInit = false;

static void broadcast(const std::string& s) {
    for (auto it = g_clients.begin(); it != g_clients.end();) {
        const int r = ::send(*it, s.data(), (int)s.size(), 0);
        if (r == SOCKET_ERROR) {
            ::closesocket(*it);
            it = g_clients.erase(it);
        } else {
            ++it;
        }
    }
}

static void netPoll() {
    if (g_listen == INVALID_SOCKET) return;
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(g_listen, &fds);
    timeval tv{0, 0};
    if (::select(0, &fds, nullptr, nullptr, &tv) > 0) {
        SOCKET c = ::accept(g_listen, nullptr, nullptr);
        if (c != INVALID_SOCKET) {
            u_long nb = 1;
            ::ioctlsocket(c, FIONBIO, &nb);
            g_clients.push_back(c);
        }
    }
}

static void netInit() {
    WSADATA wsa;
    if (::WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return;
    g_listen = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_listen == INVALID_SOCKET) return;
    u_long nb = 1;
    ::ioctlsocket(g_listen, FIONBIO, &nb);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = ::htons(9001);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(g_listen, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        ::listen(g_listen, 4) != 0) {
        ::closesocket(g_listen);
        g_listen = INVALID_SOCKET;
        ::OutputDebugStringA("scuwpp: TCP 9001 listener unavailable\n");
        return;
    }
    g_netInit = true;
}

// --- Init --------------------------------------------------------------------
void init() {
    std::wstring dir;
    try {
        dir = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
    } catch (winrt::hresult_error& e) {
        char msg[256];
        std::snprintf(msg, sizeof(msg), "scuwpp: LocalFolder unavailable hr=0x%08lX\n",
                      (unsigned long)e.code().value);
        ::OutputDebugStringA(msg);
        netInit();
        return;
    }
    std::wstring path = dir + L"\\scuwpp.log";
    // CreateFileW is desktop-only; under WINAPI_FAMILY_APP use CreateFile2.
    g_file = ::CreateFile2(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                           CREATE_ALWAYS, nullptr);
    if (g_file == INVALID_HANDLE_VALUE) {
        ::OutputDebugStringA("scuwpp: CreateFile2(scuwpp.log) failed\n");
    }
    netInit();
}

// --- Emit --------------------------------------------------------------------
static char* stamp(char buf[32]) {
    SYSTEMTIME st;
    ::GetLocalTime(&st);
    std::snprintf(buf, 32, "%02u:%02u:%02u.%03u ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return buf;
}

void line(const char* fmt, ...) {
    char stampBuf[32];
    char msg[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    std::lock_guard<std::mutex> lock(g_mutex);
    std::string out;
    out.reserve(std::strlen(msg) + 40);
    out += stamp(stampBuf);
    out += msg;
    out += "\n";

    ::OutputDebugStringA(out.c_str());
    if (g_file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        ::WriteFile(g_file, out.data(), (DWORD)out.size(), &written, nullptr);
        ::FlushFileBuffers(g_file);
    }
    if (g_netInit) {
        netPoll();
        broadcast(out);
    }
}

void hex(const char* what, unsigned long value) {
    line("%s = 0x%08lX (%lu)", what, value, value);
}

} // namespace Log
