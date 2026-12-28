// SCUWPP Spike 1: UWP shell + log sidecar + embedded Corretto 25 JIT.
//
// Pass criteria (must be verified ON CONSOLE, without a debugger attached):
//   1. App launches, activates fast (no ~250ms watchdog kill), shows for a while.
//   2. scuwpp.log exists in LocalState with the full boot trace.
//   3. [wx] probe executed generated code -> codeGeneration + W^X flip works.
//   4. [jvm] lines show a clean JNI_CreateJavaVM + JitTest.main run.
//   5. jit.log in LocalState contains C2 compilation entries ("C2" / "n" tier-4).
//   6. spike1-result.txt in LocalState has the Java environment dump.
//
// Layout expectation inside the MSIX (see scripts\package.ps1):
//   SCUWPP.exe
//   jre\bin\server\jvm.dll   (jlink-trimmed Corretto 25, java.base only)
//   app\spike\JitTest.class
//
// This spike intentionally does no rendering: a blank screen for a few seconds
// then exit is a PASS, as long as the logs prove the chain.

#include "Logger.h"
#include "JvmHost.h"

#include <windows.h>
#include <collection.h>
#include <thread>

using namespace Windows::ApplicationModel::Core;
using namespace Windows::ApplicationModel::Activation;
using namespace Windows::UI::Core;
using namespace Windows::Storage;

namespace {

std::wstring dirOf(Platform::String^ s) { return s ? std::wstring(s->Data()) : std::wstring(); }

std::string narrow(const std::wstring& w) {
  const int n = ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
  std::string s((size_t)(n > 0 ? n - 1 : 0), '\0');
  if (n > 0) ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
  return s;
}

void runSpike() {
  LOG("=== SCUWPP Spike 1 start ===");
  {
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (::GlobalMemoryStatusEx(&ms)) {
      Log::hex("[mem] dwMemoryLoad(%)", ms.dwMemoryLoad);
      Log::hex("[mem] ullTotalPhys", (unsigned long)(ms.ullTotalPhys / (1024 * 1024)));
      Log::hex("[mem] ullAvailPhys(MB)", (unsigned long)(ms.ullAvailPhys / (1024 * 1024)));
    } else {
      LOGERR("[mem] GlobalMemoryStatusEx");
    }
  }

  LOG("[wx] running code-generation / W^X probe");
  const bool wxOk = Spike1::probeCodeGeneration();
  LOG("[wx] probe result: %s", wxOk ? "PASS" : "FAIL");

  std::wstring pkgRoot, localState;
  try {
    pkgRoot = dirOf(Package::Current->InstalledLocation->Path);
    LOG("[fs] package root: %s", narrow(pkgRoot).c_str());
    localState = dirOf(ApplicationData::Current->LocalFolder->Path);
    LOG("[fs] localState: %s", narrow(localState).c_str());
  } catch (Platform::Exception^ e) {
    LOG("[fs] WinRT path query threw hr=0x%08X", (unsigned)e->HResult);
  }

  const bool javaOk = Spike1::runJava(pkgRoot, localState);

  LOG("=== SCUWPP Spike 1 end: wx=%s java=%s ===", wxOk ? "PASS" : "FAIL", javaOk ? "PASS" : "FAIL");
}

} // namespace

// --- IFrameworkView ---------------------------------------------------------
// Namespace scuwpp matches EntryPoint="scuwpp.App" in Package.appxmanifest.
namespace scuwpp {

ref class AppView sealed : public IFrameworkView {
public:
  virtual void Initialize(CoreApplicationView^ applicationView) {
    LOG("[app] Initialize");
    applicationView->Activated +=
        ref new TypedEventHandler<CoreApplicationView^, IActivatedEventArgs^>(this, &AppView::OnActivated);
  }

  virtual void SetWindow(CoreWindow^ window) {
    LOG("[app] SetWindow size=%lux%lu",
        (unsigned long)window->Bounds.Width, (unsigned long)window->Bounds.Height);
    // NOTE: CoreWindow always reports 1920x1080 on Xbox - do not trust it
    // for real output resolution (Phase 2 concern).
  }

  virtual void Load(Platform::String^ entryPoint) {
    LOG("[app] Load entryPoint=%s", entryPoint ? "given" : "(null)");
  }

  virtual void Run() {
    LOG("[app] Run - activation satisfied, starting spike worker");
    // Activation already happened before Run(); doing the heavy work here
    // does not violate the ~250ms activation watchdog.
    runSpike();
    LOG("[app] closing CoreWindow (app will exit)");
    CoreWindow::GetForCurrentThread()->Close();
  }

  virtual void Uninitialize() {
    LOG("[app] Uninitialize");
  }

private:
  void OnActivated(CoreApplicationView^ sender, IActivatedEventArgs^ args) {
    LOG("[app] Activated kind=%d", (int)args->Kind);
    CoreWindow::GetForCurrentThread()->Activate();
  }
};

ref class App sealed : public IFrameworkViewSource {
public:
  virtual IFrameworkView^ CreateView() { return ref new AppView(); }
};

} // namespace scuwpp

int main(Platform::Array<Platform::String^>^ args) {
  Log::init();
  LOG("[app] main - CoreApplication::Run next");
  CoreApplication::Run(ref new scuwpp::App());
  LOG("[app] main - CoreApplication::Run returned");
  return 0;
}
