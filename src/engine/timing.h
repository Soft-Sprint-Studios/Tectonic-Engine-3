/* SPDX-License-Identifier: 0BSD */
#pragma once

namespace Time
{
    void Update();

    float DeltaTime();
    float TotalTime();
    unsigned int FPS();
} // namespace Time