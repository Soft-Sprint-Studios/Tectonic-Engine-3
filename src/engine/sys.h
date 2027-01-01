/* SPDX-License-Identifier: 0BSD */
#pragma once

namespace Sys
{
    bool Init(int argc, char** argv);
    void RunFrame();
    void Shutdown();
    bool ShouldExit();
} // namespace Sys