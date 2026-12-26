// SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: LicenseRef-NvidiaProprietary
//
// Cwperage helper: exports a function that flushes gcwp .gcda data for this
// shared library.  Compiled only when WPRUNTIME_ENABLE_CWPERAGE is ON.
//
// Background: GCC's gcwp writes .gcda files from a __attribute__((destructor))
// that runs at process exit, AFTER all atexit() handlers.  Carbonite's atexit
// handlers call into Python, which triggers a Fatal Python error (GIL released)
// and an abort/segfault that kills the process before gcwp's destructor runs.
//
// Fix: the cwperage conftest.py calls this function on each loaded wpruntime
// .so BEFORE exit(), ensuring cwperage data is written while the process is
// still healthy.

extern "C" void __gcwp_dump(void);

// __attribute__((used)) prevents --gc-sections from stripping this function
// even though nothing within the .so references it.
extern "C" __attribute__((visibility("default"), used))
void wpruntime_gcwp_flush(void)
{
    __gcwp_dump();
}
