// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

// NOTE: This file is included verbatim in documentation via literalinclude.
// Tutorial marker comments below define the included range.

// [tutorial-start]
#include "wpphysx/wpphysx.h"
#include "wpphysx/wpphysx_config.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

// Count files matching *_rec.wpd in the given directory.
static int count_wpd_files(const fs::path& dir) {
    int count = 0;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        const auto name = entry.path().filename().string();
        if (name.size() > 8 && name.substr(name.size() - 8) == "_rec.wpd")
            ++count;
    }
    return count;
}

int main() {
#if defined(__aarch64__) || defined(_M_ARM64)
    printf("OmniPVD is not supported on aarch64, skipping.\n");
    return 0;
#endif

    // Create a temporary output directory for WPD recording
    fs::path output_dir = fs::temp_directory_path() / "wpphysx_pvd_cpp_sample";
    std::error_code ec;
    fs::create_directories(output_dir, ec);
    if (ec) {
        fprintf(stderr, "Failed to create directory '%s': %s\n",
                output_dir.string().c_str(), ec.message().c_str());
        return 1;
    }
    std::string dir_str = output_dir.string();
    printf("OmniPVD recording directory: %s\n", dir_str.c_str());

    // Configure OmniPVD recording via typed config entries.
    // Both must be set before instance creation -- the recording pipeline
    // initializes during physics engine startup.
    wpphysx_config_entry_t config[] = {
        wpphysx_config_entry_omnipvd_wpd_recording_directory(wpphysx_cstr(dir_str.c_str())),
        wpphysx_config_entry_omnipvd_output_enabled(true),
    };

    wpphysx_create_args create_args = WPPHYSX_CREATE_ARGS_DEFAULT;
    create_args.config_entries = config;
    create_args.config_entry_count = 2;
    wpphysx_handle_t handle = 0;

    wpphysx_result_t r = wpphysx_create_instance(&create_args, &handle);
    if (r.status != WPPHYSX_API_SUCCESS) {
        wpphysx_string_t err = wpphysx_get_last_error();
        fprintf(stderr, "Failed to create PhysX instance: %.*s\n",
                (int)(err.ptr ? err.length : 0), err.ptr ? err.ptr : "");
        return 1;
    }

    // Load USD scene
    wpphysx_string_t path_str = wpphysx_cstr(WPPHYSX_TEST_DATA "/simple_physics_scene.usda");
    wpphysx_string_t prefix_str = {nullptr, 0};
    wpphysx_usd_handle_t usd_handle = 0;

    wpphysx_enqueue_result_t add_result = wpphysx_add_usd(handle, path_str, prefix_str, &usd_handle);
    if (add_result.status != WPPHYSX_API_SUCCESS) {
        wpphysx_string_t err = wpphysx_get_last_error();
        fprintf(stderr, "Failed to load USD: %.*s\n",
                (int)(err.ptr ? err.length : 0), err.ptr ? err.ptr : "");
        wpphysx_destroy_instance(handle);
        return 1;
    }

    // Run simulation steps -- OmniPVD records each frame
    const float dt = 1.0f / 60.0f;
    const int n_steps = 10;
    printf("Running %d simulation steps...\n", n_steps);

    for (int i = 0; i < n_steps; i++) {
        float current_time = static_cast<float>(i) * dt;
        wpphysx_result_t step_r = wpphysx_step_sync(handle, dt, current_time);
        if (step_r.status != WPPHYSX_API_SUCCESS) {
            wpphysx_string_t err = wpphysx_get_last_error();
            fprintf(stderr, "Step %d failed: %.*s\n", i,
                    (int)(err.ptr ? err.length : 0), err.ptr ? err.ptr : "");
            wpphysx_destroy_instance(handle);
            return 1;
        }
    }

    printf("Simulation complete.\n");

    // Destroying the instance finalizes the recording:
    // tmp.wpd is renamed to a timestamped *_rec.wpd file.
    wpphysx_destroy_instance(handle);

    // Verify that at least one WPD file was produced.
    // Return non-zero if not, so CI can catch regressions.
    int wpd_count = count_wpd_files(output_dir);
    if (wpd_count > 0) {
        printf("Recorded %d WPD file(s) in %s\n", wpd_count, dir_str.c_str());
        printf("Cleanup complete\n");
        return 0;
    }

    fprintf(stderr, "FAIL: No WPD files found in %s\n", dir_str.c_str());
    return 1;
}
// [tutorial-end]
