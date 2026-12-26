// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

// NOTE: This file is included verbatim in documentation via literalinclude.
// Tutorial marker comments below define the included range.

// Compile-time check: fail compilation if C++ compiler is used (for internal testing)
#ifdef __cplusplus
#error "This file should be compiled as C, not C++"
#endif

// [tutorial-start]
#include "wpphysx/wpphysx.h"
#include <stdio.h>

int main() {
  // Create PhysX instance with default args
  wpphysx_create_args create_args = WPPHYSX_CREATE_ARGS_DEFAULT;
  wpphysx_handle_t handle = 0;
  
  wpphysx_result_t result = wpphysx_create_instance(&create_args, &handle);
  if (result.status != WPPHYSX_API_SUCCESS) {
    fprintf(stderr, "Failed to create PhysX instance\n");
    return 1;
  }

  // Load USD scene
  wpphysx_string_t path_str = wpphysx_cstr(WPPHYSX_TEST_DATA "/simple_physics_scene.usda");
  wpphysx_string_t prefix_str = {NULL, 0};
  wpphysx_usd_handle_t usd_handle = 0;
  
  wpphysx_enqueue_result_t add_result = wpphysx_add_usd(handle, path_str, prefix_str, &usd_handle);
  if (add_result.status != WPPHYSX_API_SUCCESS) {
    fprintf(stderr, "Failed to load USD\n");
    wpphysx_destroy_instance(handle);
    return 1;
  }

  // Step the simulation
  wpphysx_enqueue_result_t step_result = wpphysx_step(handle, 0.016f, 0.0f);
  if (step_result.status != WPPHYSX_API_SUCCESS) {
    fprintf(stderr, "Failed to step simulation\n");
    wpphysx_destroy_instance(handle);
    return 1;
  }

  // Wait for step to complete
  wpphysx_op_wait_result_t step_wait_result = {0};
  wpphysx_result_t step_wait_status = wpphysx_wait_op(handle, step_result.op_index, UINT64_MAX, &step_wait_result);
  int step_ok = (step_wait_status.status == WPPHYSX_API_SUCCESS && step_wait_result.num_errors == 0);
  wpphysx_destroy_wait_result(&step_wait_result);
  if (!step_ok) {
    fprintf(stderr, "Simulation step failed\n");
    wpphysx_destroy_instance(handle);
    return 1;
  }

  printf("Simulation step completed successfully\n");

  wpphysx_destroy_instance(handle);
  printf("Cleanup complete\n");

  return 0;
}
// [tutorial-end]
