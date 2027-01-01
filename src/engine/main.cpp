/* SPDX-License-Identifier: 0BSD */
#include "engine_api.h"
#include "sys.h"

ENGINE_API int Engine_Main(int argc, char** argv)
{
    if (!Sys::Init(argc, argv))
        return -1;

    // Engine Loop
    while (!Sys::ShouldExit())
        Sys::RunFrame();

    Sys::Shutdown();

    return 0;
}