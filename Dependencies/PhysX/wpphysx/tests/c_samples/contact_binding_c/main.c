// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

// NOTE: This file is included verbatim in documentation via literalinclude.
// Tutorial marker comments below define the included range.

#include <wpphysx/wpphysx.h>
#include <wpphysx/wpphysx_types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
#error "This file must be compiled as C, not C++"
#endif

static int check_result(wpphysx_result_t r, const char* ctx)
{
    if (r.status != WPPHYSX_API_SUCCESS) {
        fprintf(stderr, "ERROR in %s: ", ctx);
        wpphysx_string_t err = wpphysx_get_last_error();
        if (err.ptr && err.length > 0)
            fprintf(stderr, "%.*s\n", (int)err.length, err.ptr);
        else
            fprintf(stderr, "status=%d\n", (int)r.status);
        return 0;
    }
    return 1;
}

static int check_enqueue(wpphysx_enqueue_result_t r, const char* ctx)
{
    if (r.status != WPPHYSX_API_SUCCESS) {
        fprintf(stderr, "ERROR in %s: ", ctx);
        wpphysx_string_t err = wpphysx_get_last_error();
        if (err.ptr && err.length > 0)
            fprintf(stderr, "%.*s\n", (int)err.length, err.ptr);
        else
            fprintf(stderr, "status=%d\n", (int)r.status);
        return 0;
    }
    return 1;
}

static int wait_op(wpphysx_handle_t handle, wpphysx_op_index_t op_index, const char* ctx)
{
    wpphysx_op_wait_result_t wait_result = {0};
    wpphysx_result_t r = wpphysx_wait_op(handle, op_index, UINT64_MAX, &wait_result);
    int has_errors = (wait_result.num_errors > 0);
    wpphysx_destroy_wait_result(&wait_result);
    if (has_errors) {
        fprintf(stderr, "ERROR in %s: async operation failed\n", ctx);
        return 0;
    }
    if (r.status != WPPHYSX_API_SUCCESS) {
        fprintf(stderr, "ERROR in %s: wait failed (status=%d)\n", ctx, (int)r.status);
        return 0;
    }
    return 1;
}

/* Allocate a 2-D float32 DLTensor on the CPU. Caller frees data and shape. */
static DLTensor make_tensor_f32_2d(size_t rows, size_t cols, float** out_data, int64_t** out_shape)
{
    DLTensor t;
    memset(&t, 0, sizeof(DLTensor));
    *out_data  = (float*)calloc(rows * cols, sizeof(float));
    *out_shape = (int64_t*)malloc(2 * sizeof(int64_t));
    (*out_shape)[0] = (int64_t)rows;
    (*out_shape)[1] = (int64_t)cols;
    t.data         = *out_data;
    t.ndim         = 2;
    t.shape        = *out_shape;
    t.strides      = NULL;
    t.byte_offset  = 0;
    t.dtype.code   = kDLFloat;
    t.dtype.bits   = 32;
    t.dtype.lanes  = 1;
    t.device.device_type = kDLCPU;
    t.device.device_id   = 0;
    return t;
}

/* Allocate a 3-D float32 DLTensor on the CPU. Caller frees data and shape. */
static DLTensor make_tensor_f32_3d(size_t d0, size_t d1, size_t d2,
                                   float** out_data, int64_t** out_shape)
{
    DLTensor t;
    memset(&t, 0, sizeof(DLTensor));
    *out_data  = (float*)calloc(d0 * d1 * d2, sizeof(float));
    *out_shape = (int64_t*)malloc(3 * sizeof(int64_t));
    (*out_shape)[0] = (int64_t)d0;
    (*out_shape)[1] = (int64_t)d1;
    (*out_shape)[2] = (int64_t)d2;
    t.data         = *out_data;
    t.ndim         = 3;
    t.shape        = *out_shape;
    t.strides      = NULL;
    t.byte_offset  = 0;
    t.dtype.code   = kDLFloat;
    t.dtype.bits   = 32;
    t.dtype.lanes  = 1;
    t.device.device_type = kDLCPU;
    t.device.device_id   = 0;
    return t;
}

int main(void)
{
    wpphysx_result_t r;
    wpphysx_enqueue_result_t er;

    // [tutorial-start]
    /* 1. Initialize SDK */
    wpphysx_create_args args = WPPHYSX_CREATE_ARGS_DEFAULT;
    args.device = WPPHYSX_DEVICE_CPU;

    wpphysx_handle_t handle = 0;
    r = wpphysx_create_instance(&args, &handle);
    if (!check_result(r, "wpphysx_create_instance")) return 1;

    /* 2. Load scene */
    wpphysx_usd_handle_t usd_handle = 0;
    er = wpphysx_add_usd(handle,
                         wpphysx_cstr(WPPHYSX_TEST_DATA "/boxes_falling_on_groundplane.usda"),
                         (wpphysx_string_t){NULL, 0}, &usd_handle);
    if (!check_enqueue(er, "wpphysx_add_usd")) { wpphysx_destroy_instance(handle); return 1; }
    if (!wait_op(handle, er.op_index, "add_usd")) { wpphysx_destroy_instance(handle); return 1; }

    /* 3. Create contact binding BEFORE the first step.
     *    sensor: the falling box.  filter: the ground plane. */
    wpphysx_string_t sensors[1];
    sensors[0] = wpphysx_cstr("/World/Cube1");

    wpphysx_string_t filters[1];
    filters[0] = wpphysx_cstr("/World/GroundPlane/CollisionMesh");

    wpphysx_contact_binding_handle_t cb = 0;
    r = wpphysx_create_contact_binding(
        handle,
        sensors, 1,     /* 1 sensor pattern */
        filters, 1,     /* 1 filter pattern per sensor */
        256,            /* max raw contact pairs */
        &cb);
    if (!check_result(r, "wpphysx_create_contact_binding")) {
        wpphysx_destroy_instance(handle); return 1;
    }

    /* 4. Query matched sensor / filter counts */
    int32_t sensor_count = 0, filter_count = 0;
    r = wpphysx_get_contact_binding_spec(handle, cb, &sensor_count, &filter_count);
    if (!check_result(r, "wpphysx_get_contact_binding_spec")) {
        wpphysx_destroy_contact_binding(handle, cb);
        wpphysx_destroy_instance(handle);
        return 1;
    }
    printf("Sensors: %d  Filters per sensor: %d\n", sensor_count, filter_count);

    /* 5. Simulate until the box lands */
    for (int i = 0; i < 120; i++) {
        er = wpphysx_step(handle, 1.0f / 60.0f, 0.0f);
        if (!check_enqueue(er, "wpphysx_step")) {
            wpphysx_destroy_contact_binding(handle, cb);
            wpphysx_destroy_instance(handle);
            return 1;
        }
    }
    if (!wait_op(handle, er.op_index, "step")) {
        wpphysx_destroy_contact_binding(handle, cb);
        wpphysx_destroy_instance(handle);
        return 1;
    }

    /* 6. Read net contact forces: shape [S, 3].
     *    dt is taken automatically from the last wpphysx_step() call. */
    float* net_data   = NULL;
    int64_t* net_shp  = NULL;
    DLTensor net_tensor = make_tensor_f32_2d(
        (size_t)sensor_count, 3, &net_data, &net_shp);

    r = wpphysx_read_contact_net_forces(handle, cb, &net_tensor);
    if (!check_result(r, "wpphysx_read_contact_net_forces")) {
        free(net_data); free(net_shp);
        wpphysx_destroy_contact_binding(handle, cb);
        wpphysx_destroy_instance(handle);
        return 1;
    }
    printf("Net contact forces [%d, 3]:\n", sensor_count);
    for (int s = 0; s < sensor_count; s++) {
        printf("  sensor %d: fx=%.3f  fy=%.3f  fz=%.3f\n",
               s,
               net_data[s * 3 + 0],
               net_data[s * 3 + 1],
               net_data[s * 3 + 2]);
    }
    free(net_data); free(net_shp);

    /* 7. Read contact force matrix: shape [S, F, 3]. */
    float* mat_data   = NULL;
    int64_t* mat_shp  = NULL;
    DLTensor mat_tensor = make_tensor_f32_3d(
        (size_t)sensor_count, (size_t)filter_count, 3,
        &mat_data, &mat_shp);

    r = wpphysx_read_contact_force_matrix(handle, cb, &mat_tensor);
    if (!check_result(r, "wpphysx_read_contact_force_matrix")) {
        free(mat_data); free(mat_shp);
        wpphysx_destroy_contact_binding(handle, cb);
        wpphysx_destroy_instance(handle);
        return 1;
    }
    printf("Contact force matrix [%d, %d, 3]:\n", sensor_count, filter_count);
    for (int s = 0; s < sensor_count; s++) {
        for (int f = 0; f < filter_count; f++) {
            int base = (s * filter_count + f) * 3;
            printf("  [%d][%d]: fx=%.3f  fy=%.3f  fz=%.3f\n",
                   s, f,
                   mat_data[base + 0],
                   mat_data[base + 1],
                   mat_data[base + 2]);
        }
    }
    free(mat_data); free(mat_shp);

    printf("Contact binding sample completed successfully\n");

    /* 8. Destroy contact binding */
    wpphysx_destroy_contact_binding(handle, cb);
    // [tutorial-end]

    wpphysx_destroy_instance(handle);
    printf("Cleanup complete\n");

    return 0;
}
