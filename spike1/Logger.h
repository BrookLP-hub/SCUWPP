#pragma once
// Log sidecar: every line goes to (1) LocalState\scuwpp.log,
// (2) OutputDebugString, (3) any LAN client connected to TCP 9001.
// Nothing in the app is allowed to fail silently - console runs are
// headless and the debugger is unreliable.

#include <string>

namespace Log {

void init();
void line(const char* fmt, ...);
void hex(const char* what, unsigned long value);

} // namespace Log

#define LOG(...) Log::line(__VA_ARGS__)
#define LOGERR(what) Log::line("%s FAILED gle=%lu line=%d", (what), GetLastError(), __LINE__)
