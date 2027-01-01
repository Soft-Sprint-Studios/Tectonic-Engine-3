/* SPDX-License-Identifier: 0BSD */
#pragma once

#if defined(_WIN32) || defined(_WIN64)
#define PLATFORM_WINDOWS
#elif defined(__linux__)
#define PLATFORM_LINUX
#else
#error "Unsupported platform"
#endif

#if defined(_WIN64) || defined(__x86_64__) || defined(__ppc64__)
#define ARCH_64BIT
#else
#error "Unsupported architecture"
#endif

#if defined(_MSC_VER)
#define COMPILER_MSVC
#elif defined(__GNUC__)
#define COMPILER_GCC
#else
#error "Unsupported compiler"
#endif

#if defined(PLATFORM_WINDOWS)
#define OS_STRING "Windows"
#else
#define OS_STRING "Linux"
#endif

#if defined(COMPILER_MSVC)
#define COMPILER_STRING "MSVC"
#elif defined(COMPILER_GCC)
#define COMPILER_STRING "GCC"
#else
#error "Unsupported compiler"
#endif

#if defined(ARCH_64BIT)
#define ARCH_STRING "x64"
#else
#error "Unsupported architecture"
#endif
