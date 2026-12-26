// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//


// Shared DLL export/import macro for wpphysx
// This header is included by all public API headers to ensure consistent symbol visibility

#ifndef WPPHYSX_EXPORT_H
#define WPPHYSX_EXPORT_H

// Define export/import macros for Windows DLL and GCC visibility
#if defined(_WIN32) || defined(_WIN64)
    #ifdef WPPHYSX_EXPORTS
        #define WPPHYSX_API __declspec(dllexport)
    #else
        #define WPPHYSX_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) && __GNUC__ >= 4
    #define WPPHYSX_API __attribute__((visibility("default")))
#else
    #define WPPHYSX_API
#endif

// Cross-platform deprecation macros for public API declarations.
// Usage:
//   WPPHYSX_API WPPHYSX_DEPRECATED return_t func(...);
//   WPPHYSX_API WPPHYSX_DEPRECATED_MSG("use new_func()") return_t old_func(...);
#if defined(__cplusplus) && (__cplusplus >= 201402L)
    // C++14 standard attribute - best diagnostics for modern C++ consumers
    #define WPPHYSX_DEPRECATED [[deprecated]]
    #define WPPHYSX_DEPRECATED_MSG(msg) [[deprecated(msg)]]
#elif defined(_MSC_VER)
    #define WPPHYSX_DEPRECATED __declspec(deprecated)
    #define WPPHYSX_DEPRECATED_MSG(msg) __declspec(deprecated(msg))
#elif defined(__clang__) || defined(__GNUC__)
    #define WPPHYSX_DEPRECATED __attribute__((deprecated))
    #define WPPHYSX_DEPRECATED_MSG(msg) __attribute__((deprecated(msg)))
#else
    #define WPPHYSX_DEPRECATED
    #define WPPHYSX_DEPRECATED_MSG(msg)
#endif

#endif // WPPHYSX_EXPORT_H
