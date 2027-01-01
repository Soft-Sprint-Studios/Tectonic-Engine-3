/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "platform.h"

#ifdef PLATFORM_WINDOWS
#ifdef ENGINE_BUILD
#define ENGINE_API extern "C" __declspec(dllexport)
#else
#define ENGINE_API extern "C" __declspec(dllimport)
#endif
#else
#define ENGINE_API extern "C"
#endif