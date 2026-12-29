#pragma once
// In-process JVM bootstrap: load packaged Corretto 25 jvm.dll via
// LoadPackagedLibrary and create the VM via JNI. No plain LoadLibrary or
// VirtualAlloc anywhere - both fail in the AppContainer.

#include <string>

namespace Spike1 {

// Proves the codeGeneration capability end to end:
//   VirtualAllocFromApp(RW) -> write x64 code -> VirtualProtectFromApp(EXEC)
//   -> call it -> flip back -> free.
// This is the exact W^X pattern the HotSpot JIT itself needs on UWP.
bool probeCodeGeneration();

// Loads jre\bin\server\jvm.dll from the package, creates the JVM, runs
// spike.JitTest.main(localStatePath), then scuwpp.EngineSmoke.main(localStatePath).
// Returns the JIT workload result. When engineResult is non-null, it receives
// the independent engine smoke result.
bool runJava(const std::wstring& packageRoot, const std::wstring& localState,
             bool* engineResult = nullptr);

bool runJavaSdlSmoke(const std::wstring& packageRoot, const std::wstring& localState);

} // namespace Spike1
