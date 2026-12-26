// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

// NOTE: This file is included verbatim in documentation via literalinclude.
// Tutorial marker comments below define the included range.

// [tutorial-start]
#include "wpphysx/wpphysx.h"
#include "wpphysx/wpphysx_types.h"

// PhysX SDK headers (shipped with the wpphysx SDK under include/physx/)
#include "PxRigidDynamic.h"
#include "foundation/PxTransform.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static bool check_result(wpphysx_result_t result, const char* context) {
    if (result.status != WPPHYSX_API_SUCCESS) {
        wpphysx_string_t err = wpphysx_get_last_error();
        fprintf(stderr, "ERROR in %s: ", context);
        if (err.ptr && err.length > 0) {
            fprintf(stderr, "%.*s\n", (int)err.length, err.ptr);
        } else {
            fprintf(stderr, "status=%d\n", (int)result.status);
        }
        return false;
    }
    return true;
}

static bool wait_op(wpphysx_handle_t handle, wpphysx_op_index_t op_index, const char* context) {
    wpphysx_op_wait_result_t wait_result = {};
    wpphysx_result_t result = wpphysx_wait_op(handle, op_index, 10ULL * 1000 * 1000 * 1000, &wait_result);

    bool ok = (result.status == WPPHYSX_API_SUCCESS && wait_result.num_errors == 0);
    if (!ok) {
        fprintf(stderr, "ERROR in %s: %s\n", context,
                wait_result.num_errors > 0 ? "async operation failed" : "wait failed");
    }
    wpphysx_destroy_wait_result(&wait_result);
    return ok;
}

int main() {
    printf("=== wpphysx PhysX Interop (C++ API) ===\n");

    // 1. Create instance (CPU mode for simplicity)
    wpphysx_handle_t handle = 0;
    wpphysx_create_args args = WPPHYSX_CREATE_ARGS_DEFAULT;
    args.device = WPPHYSX_DEVICE_CPU;

    wpphysx_result_t result = wpphysx_create_instance(&args, &handle);
    if (!check_result(result, "create_instance"))
        return 1;

    printf("Instance created.\n");

    // 2. Load USD scene (simple_physics_scene.usda includes a kinematic body)
    wpphysx_usd_handle_t usd_handle = 0;
    wpphysx_enqueue_result_t add_result = wpphysx_add_usd(
        handle,
        WPPHYSX_LITERAL(WPPHYSX_TEST_DATA "/simple_physics_scene.usda"),
        WPPHYSX_LITERAL(""),
        &usd_handle);

    if (add_result.status != WPPHYSX_API_SUCCESS) {
        wpphysx_string_t err = wpphysx_get_last_error();
        fprintf(stderr, "Failed to load USD scene\n");
        if (err.ptr) {
            fprintf(stderr, "%.*s\n", (int)err.length, err.ptr);
        }
        wpphysx_destroy_instance(handle);
        return 1;
    }
    if (!wait_op(handle, add_result.op_index, "add_usd")) {
        wpphysx_destroy_instance(handle);
        return 1;
    }

    printf("USD scene loaded.\n");

    // 3. Step once to initialize physics
    wpphysx_enqueue_result_t step_result = wpphysx_step(handle, 1.0f / 60.0f, 0.0f);
    if (step_result.status != WPPHYSX_API_SUCCESS) {
        fprintf(stderr, "Failed to enqueue step\n");
        wpphysx_destroy_instance(handle);
        return 1;
    }
    if (!wait_op(handle, step_result.op_index, "initial step")) {
        wpphysx_destroy_instance(handle);
        return 1;
    }

    printf("Initial simulation step completed.\n");

    // 4. Get PhysX pointer for the kinematic cube
    //    WPPHYSX_PHYSX_TYPE_ACTOR returns either PxRigidDynamic* or PxRigidStatic*,
    //    so cast to PxRigidActor* first, then validate the concrete type.
    void* actor_ptr = nullptr;
    result = wpphysx_get_physx_ptr(
        handle, "/World/KinematicCube", WPPHYSX_PHYSX_TYPE_ACTOR, &actor_ptr);
    if (!check_result(result, "get_physx_ptr")) {
        wpphysx_destroy_instance(handle);
        return 1;
    }

    physx::PxRigidActor* rigid_actor = static_cast<physx::PxRigidActor*>(actor_ptr);
    physx::PxRigidDynamic* actor = rigid_actor->is<physx::PxRigidDynamic>();
    if (!actor) {
        fprintf(stderr, "ERROR: /World/KinematicCube is not a PxRigidDynamic\n");
        wpphysx_destroy_instance(handle);
        return 1;
    }
    printf("Got PxRigidDynamic* for /World/KinematicCube\n");

    // 5. Set kinematic target to mwpe the cube from (0,2,0) to (3,2,0)
    physx::PxTransform target(physx::PxVec3(3.0f, 2.0f, 0.0f));
    actor->setKinematicTarget(target);
    printf("Set kinematic target to (3, 2, 0)\n");

    // 6. Step again so PhysX mwpes the kinematic body to the target
    step_result = wpphysx_step(handle, 1.0f / 60.0f, 1.0f / 60.0f);
    if (step_result.status != WPPHYSX_API_SUCCESS) {
        fprintf(stderr, "Failed to enqueue step\n");
        wpphysx_destroy_instance(handle);
        return 1;
    }
    if (!wait_op(handle, step_result.op_index, "target step")) {
        wpphysx_destroy_instance(handle);
        return 1;
    }

    // 7. Read back pose via tensor binding to verify the body mwped
    wpphysx_tensor_binding_handle_t pose_binding = 0;
    wpphysx_tensor_binding_desc_t pose_desc = {};
    pose_desc.pattern = WPPHYSX_LITERAL("/World/KinematicCube");
    pose_desc.tensor_type = WPPHYSX_TENSOR_RIGID_BODY_POSE_F32;

    result = wpphysx_create_tensor_binding(handle, &pose_desc, &pose_binding);
    if (!check_result(result, "create_tensor_binding")) {
        wpphysx_destroy_instance(handle);
        return 1;
    }

    // Allocate a [1, 7] tensor: [x, y, z, qx, qy, qz, qw]
    float pose_data[7] = {};
    int64_t shape[2] = {1, 7};
    DLTensor pose_tensor = {};
    pose_tensor.data = pose_data;
    pose_tensor.ndim = 2;
    pose_tensor.shape = shape;
    pose_tensor.strides = nullptr;
    pose_tensor.byte_offset = 0;
    pose_tensor.dtype = {kDLFloat, 32, 1};
    pose_tensor.device = {kDLCPU, 0};

    result = wpphysx_read_tensor_binding(handle, pose_binding, &pose_tensor);
    if (!check_result(result, "read_tensor_binding")) {
        wpphysx_destroy_tensor_binding(handle, pose_binding);
        wpphysx_destroy_instance(handle);
        return 1;
    }

    printf("Pose after setKinematicTarget: pos=(%.3f, %.3f, %.3f) quat=(%.3f, %.3f, %.3f, %.3f)\n",
           pose_data[0], pose_data[1], pose_data[2],
           pose_data[3], pose_data[4], pose_data[5], pose_data[6]);

    // Verify the body mwped to the target position
    const float tolerance = 0.1f;
    bool mwped = (pose_data[0] > 3.0f - tolerance) && (pose_data[0] < 3.0f + tolerance) &&
                 (pose_data[1] > 2.0f - tolerance) && (pose_data[1] < 2.0f + tolerance);

    if (mwped) {
        printf("SUCCESS: Kinematic body mwped to target position via direct PhysX API call.\n");
    } else {
        fprintf(stderr, "FAILED: Expected position near (3, 2, 0), got (%.3f, %.3f, %.3f)\n",
                pose_data[0], pose_data[1], pose_data[2]);
        wpphysx_destroy_tensor_binding(handle, pose_binding);
        wpphysx_destroy_instance(handle);
        return 1;
    }

    // 8. Cleanup
    wpphysx_destroy_tensor_binding(handle, pose_binding);
    wpphysx_destroy_instance(handle);
    printf("Cleanup complete\n");

    return 0;
}
// [tutorial-end]
