/* SPDX-License-Identifier: 0BSD */
#include "platform.h"
#ifdef PLATFORM_WINDOWS
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <iostream>

using EngineMainFunc = int (*)(int, char**);

#ifdef PLATFORM_WINDOWS
// Hint Windows to prefer discrete AMD/NVIDIA GPUs over integrated ones (mostly for laptops).
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 0x00000001;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    int result = 0;
    HMODULE engineLib = LoadLibraryA("engine.dll");
    if (!engineLib)
    {
        MessageBoxA(nullptr, "Failed to load engine.dll", "Engine Error", MB_ICONERROR | MB_OK);
        return -1;
    }

    auto Engine_Main = reinterpret_cast<EngineMainFunc>(GetProcAddress(engineLib, "Engine_Main"));
    if (!Engine_Main)
    {
        MessageBoxA(nullptr, "Failed to load engine.dll", "Engine Error", MB_ICONERROR | MB_OK);
        FreeLibrary(engineLib);
        return -1;
    }

    result = Engine_Main(__argc, __argv);
    FreeLibrary(engineLib);

    return result;
}
#else
int main(int argc, char* argv[])
{
    int result = 0;
    void* engineLib = dlopen("./libEngine.so", RTLD_NOW | RTLD_GLOBAL);
    if (!engineLib)
    {
        std::cerr << "Failed to load libengine.so: " << dlerror() << std::endl;
        return -1;
    }

    dlerror();
    auto Engine_Main = reinterpret_cast<EngineMainFunc>(dlsym(engineLib, "Engine_Main"));
    if (const char* error = dlerror())
    {
        std::cerr << "Failed to load libengine.so: " << dlerror() << std::endl;
        dlclose(engineLib);
        return -1;
    }

    result = Engine_Main(argc, argv);
    dlclose(engineLib);

    return result;
}
#endif