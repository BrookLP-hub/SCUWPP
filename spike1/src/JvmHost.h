#pragma once
// In-process JVM bootstrap: load packaged Corretto 25 jvm.dll via
// LoadPackagedLibrary and create the VM via JNI. No code in here may call
// plain LoadLibrary/VirtualAlloc - those fail in the AppContainer.

#include <string>

namespace Spike1 {

// Proves the codeGeneration capability end to end:
//   VirtualAllocFromApp(RW) -> write x64 `ret` -> VirtualProtectFromApp(EXEC)
//   -> call it -> flip back -> free.
// This is the exact W^X pattern the HotSpot JIT itself needs on UWP.
bool probeCodeGeneration();

// Loads jre\bin\server\jvm.dll from the package, creates the JVM, runs
// spike.JitTest.main(localStatePath). Returns true on clean completion.
bool runJava(const std::wstring& packageRoot, const std::wstring& localState);

} // namespace Spike1
