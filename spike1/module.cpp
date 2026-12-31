// Compiles the cppwinrt 2.x factory aggregator. It is what answers
// WINRT_GetActivationFactory for "scuwpp.App", which is how the OS
// instantiates the class named by EntryPoint in AppxManifest.xml.
#include "pch.h"

#include "App.h"

#include "module.g.cpp"
