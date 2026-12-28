#pragma once
// Log sidecar: every line goes to (1) LocalState\scuwpp.log, (2) OutputDebugString,
// (3) any PC client connected to TCP 9001 (readable via `telnet <xbox-ip> 9001`).
// Nothing in the app is allowed to fail silently.

#include <windows.h>
#include <mutex>
#include <string>

namespace Log {

void init();
void line(const char* fmt, ...);
void hex(const char* what, unsigned long value);

struct InitAtStartup {
  InitAtStartup() { init(); }
};

} // namespace Log

#define LOG(...) Log::line(__VA_ARGS__)
#define LOGERR(what) Log::line("%s FAILED gle=%lu line=%d", (what), GetLastError(), __LINE__)
