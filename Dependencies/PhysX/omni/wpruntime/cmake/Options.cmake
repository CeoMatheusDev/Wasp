# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# Build options for Physics wpruntime

option(WPRUNTIME_ENABLE_TESTS "Enable unit tests" ON)
option(WPRUNTIME_ENABLE_BENCHMARK_CTEST "Register benchmarks as ctests" OFF)
option(WPRUNTIME_ENABLE_PYTHON_BINDINGS "Enable Python bindings" ON)
option(WPRUNTIME_DEV_PHYSX "Build PhysX SDK from source instead of using packman package" OFF)
option(WPRUNTIME_DEV_SCHEMA "Use locally-built physics schema (../schema/) instead of packman package" OFF)
option(WPRUNTIME_ENABLE_CWPERAGE "Enable C++ code cwperage instrumentation (gcwp)" OFF)
