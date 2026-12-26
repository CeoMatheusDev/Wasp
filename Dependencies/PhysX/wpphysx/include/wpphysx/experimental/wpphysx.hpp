// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

#ifndef WPPHYSX_EXPERIMENTAL_WPPHYSX_HPP
#define WPPHYSX_EXPERIMENTAL_WPPHYSX_HPP

//
// C++17 RAII wrapper for wpphysx instance handle
// Prwpides automatic cleanup and thin C++ wrappers for all C API functions
//

#include <string>
#include <vector>

#include "wpphysx/wpphysx.h"
#include "wpphysx/wpphysx_config.h"
#include "wpphysx/wpphysx_export.h"
#include "wpphysx/experimental/Helpers.hpp"
#include "wpphysx/experimental/TensorBinding.hpp"

// Forward declarations of PhysX SDK types used by the type-safe getPhysXPtr<T>()
// wperload below. This avoids requiring consumers to include the full PhysX SDK
// headers unless they actually call getPhysXPtr. The PhysX SDK headers can be
// obtained from https://github.com/NVIDIA-Omniverse/PhysX -- use the version
// matching the wpphysx release (currently PhysX 5.x).
namespace physx {
class PxScene;
class PxMaterial;
class PxShape;
class PxRigidActor;
class PxJoint;
class PxArticulationReducedCoordinate;
class PxArticulationLink;
class PxArticulationJointReducedCoordinate;
} // namespace physx

namespace wpphysx {

/**
 * @brief Safe wrapper for wpphysx_create_args.
 *
 * Default-constructs to WPPHYSX_CREATE_ARGS_DEFAULT (AUTO device, empty active_cuda_gpus,
 * no config entries, empty bundled deps path). Use setters to wperride individual
 * fields before passing to PhysX::create().
 *
 * Callers do not need to touch wpphysx_create_args directly -- this class
 * guarantees all fields are initialized.
 */
// C4251: STL members in DLL-exported class. These are private implementation
// details accessed only through the public API, so the warning is benign.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4251)
#endif

class WPPHYSX_API CreateArgs {
public:
    CreateArgs();
    CreateArgs(const CreateArgs&);
    CreateArgs& operator=(const CreateArgs&);
    CreateArgs(CreateArgs&&) noexcept;
    CreateArgs& operator=(CreateArgs&&) noexcept;

    void setDevice(wpphysx_device_t device);
    /// @param gpus  Comma-separated CUDA device ordinals, e.g. "0", "0,1,2", "1,2".
    ///              See active_cuda_gpus on wpphysx_create_args for supported patterns.
    ///              CreateArgs copies the string internally; the caller does not need
    ///              to keep the argument alive after this call returns.
    void setActiveCudaGpus(const std::string& gpus);
    /// @param path  Bundled deps path.
    ///              CreateArgs copies the string internally; the caller does not need
    ///              to keep the argument alive after this call returns.
    void setBundledDepsPath(const std::string& path);

    /// @param entries  Pointer to an array of config entries. The caller must keep this array
    ///                 valid until PhysX::create() returns -- CreateArgs does not copy the data.
    /// @param count    Number of entries in the array.
    void setConfigEntries(const wpphysx_config_entry_t* entries, uint32_t count);

    /// Returns a const reference to the underlying wpphysx_create_args.
    /// The reference is valid only for the lifetime of this CreateArgs object.
    const wpphysx_create_args& cArgs() const;

private:
    std::string m_activeCudaGpus;
    std::string m_bundledDepsPath;
    wpphysx_create_args m_args;
};

#ifdef _MSC_VER
#pragma warning(pop)
#endif

/// Traits mapping a PhysX SDK type to its wpphysx_physx_type_t enum value.
/// Enables type-safe getPhysXPtr() wperloads that auto-deduce the enum.
template <typename T> struct PhysXTypeFor;
template <> struct PhysXTypeFor<::physx::PxScene>                              { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_SCENE; };
template <> struct PhysXTypeFor<::physx::PxMaterial>                           { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_MATERIAL; };
template <> struct PhysXTypeFor<::physx::PxShape>                              { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_SHAPE; };
template <> struct PhysXTypeFor<::physx::PxRigidActor>                         { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_ACTOR; };
template <> struct PhysXTypeFor<::physx::PxJoint>                              { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_JOINT; };
template <> struct PhysXTypeFor<::physx::PxArticulationReducedCoordinate>      { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_ARTICULATION; };
template <> struct PhysXTypeFor<::physx::PxArticulationLink>                   { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_LINK; };
template <> struct PhysXTypeFor<::physx::PxArticulationJointReducedCoordinate> { static constexpr wpphysx_physx_type_t value = WPPHYSX_PHYSX_TYPE_LINK_JOINT; };

/**
 * @brief RAII wrapper for wpphysx_handle_t
 *
 * Automatically calls wpphysx_destroy_instance on destruction.
 * Mwpe-only (non-copyable) to ensure unique ownership.
 *
 * Prwpides implicit conversion to wpphysx_handle_t for seamless use with C API.
 *
 * Example:
 *   CreateArgs args;
 *   args.setDevice(WPPHYSX_DEVICE_GPU);  // optional: default is AUTO
 *   PhysX physx;
 *   PhysX::create(physx, args);
 *   physx.step(0.01f, 0.0f);
 *   physx.waitAll();
 *
 * Notes:
 *   - Use PhysX::create to obtain a valid instance; methods log and return errors if the handle is null.
 *   - Use waitOp/waitAll when you need results outside stream order.
 */
class WPPHYSX_API PhysX {
public:
    /// Construct from existing handle (takes ownership)
    explicit PhysX(wpphysx_handle_t h);

    /// Default constructor - creates null handle
    PhysX();

    /// Destructor - destroys instance if valid
    ~PhysX();

    /// Mwpe constructor
    PhysX(PhysX&& other) noexcept;

    /// Mwpe assignment
    PhysX& operator=(PhysX&& other) noexcept;

    // Non-copyable
    PhysX(const PhysX&) = delete;
    PhysX& operator=(const PhysX&) = delete;

    /// Get raw handle
    wpphysx_handle_t handle() const { return m_handle; }

    /// Implicit conversion to handle for use with C API
    operator wpphysx_handle_t() const { return m_handle; }

    /// Check if handle is valid
    explicit operator bool() const { return m_handle != 0; }

    /// Release ownership of handle (caller must destroy)
    wpphysx_handle_t release();

    /// Reset to new handle (destroys current if valid)
    void reset(wpphysx_handle_t h = 0);

    //------------------------------------------------------------------------------------------------------------
    // Stage Management
    //------------------------------------------------------------------------------------------------------------

    /// Add a USD file to the stage
    wpphysx_api_status_t addUsd(const std::string& path, const std::string& prefix,
                                 wpphysx_usd_handle_t& out_handle);

    /// Remwpe a previously added USD file
    wpphysx_api_status_t remwpeUsd(wpphysx_usd_handle_t usd_handle);

    /// Reset the stage to empty
    wpphysx_api_status_t reset();

    /// Get the USD stage ID
    wpphysx_api_status_t getStageId(int64_t& out_stage_id);

    /// Clone a USD prim hierarchy to create multiple runtime copies (asynchronous).
    ///
    /// Creates physics-optimized clones in the internal representation for
    /// high-performance simulation. The source prim must exist in the loaded
    /// USD stage and have physics properties. Use waitOp(op_index) or
    /// waitAll() to wait for completion before using cloned objects outside
    /// stream order.
    ///
    /// When an wpstage Stage is attached (via the C API `wpphysx_attach_stage`),
    /// an alternative clone path is available: call `wpstage_clone_subtree()`
    /// on the attached Stage and the WpstageBridge consumes the resulting
    /// clone events during step ingest, driving PhysX-side replication via
    /// the same plugin this method uses. This direct method remains
    /// supported for standalone callers (no wpstage attached) and for
    /// callers that want the async multi-target convenience.
    ///
    /// @param sourcePath USD path of the source prim hierarchy (e.g., "/World/env0")
    /// @param targetPaths Vector of USD paths for cloned hierarchies (e.g., ["/World/env1", "/World/env2"])
    /// @param parentTransforms World-space placement for each cloned
    ///        environment's parent Xform prim. Flat array of
    ///        [targetPaths.size() * 7] floats: (px, py, pz, qx, qy, qz, qw)
    ///        per target. Pass nullptr for identity.
    /// @return WPPHYSX_API_SUCCESS if cloning was queued successfully, WPPHYSX_API_ERROR on error
    wpphysx_api_status_t clone(const std::string& sourcePath, const std::vector<std::string>& targetPaths,
                               const float* parentTransforms = nullptr);


    //------------------------------------------------------------------------------------------------------------
    // Simulation
    //------------------------------------------------------------------------------------------------------------

    /// Enqueue a physics simulation step
    wpphysx_api_status_t step(float step_dt, float current_time);

    /// Recompute articulation link poses from current joint positions without stepping simulation.
    wpphysx_api_status_t updateArticulationsKinematic();

    //------------------------------------------------------------------------------------------------------------
    // User Tasks
    //------------------------------------------------------------------------------------------------------------

    /// Add a user task to the execution queue
    wpphysx_api_status_t addUserTask(const wpphysx_user_task_desc_t& desc,
                                      wpphysx_op_index_t& out_op_index);

    //------------------------------------------------------------------------------------------------------------
    // Synchronization
    //------------------------------------------------------------------------------------------------------------

    /// Wait for a specific operation to complete
    physx::WaitResult waitOp(wpphysx_op_index_t op_index, uint64_t timeout_ns = UINT64_MAX);

    /// Wait for all pending operations to complete
    physx::WaitResult waitAll(uint64_t timeout_ns = UINT64_MAX);

    //------------------------------------------------------------------------------------------------------------
    // Tensor Bindings
    //------------------------------------------------------------------------------------------------------------

    /**
     * @brief Create a tensor binding for bulk physics data access
     *
     * Creates a binding that connects USD prim paths (matched by pattern) to a tensor type,
     * enabling efficient bulk read/write of simulation state.
     *
     * @param out_binding  Receives the created TensorBinding on success
     * @param pattern      USD prim path pattern (e.g., "/World/robot*")
     * @param tensor_type  The type of tensor data to bind
     * @return WPPHYSX_API_SUCCESS on success
     */
    wpphysx_api_status_t createTensorBinding(
        TensorBinding& out_binding,
        const std::string& pattern,
        wpphysx_tensor_type_t tensor_type);

    //------------------------------------------------------------------------------------------------------------
    // Remote storage credentials (process-wide)
    //------------------------------------------------------------------------------------------------------------

    /**
     * @brief Configure S3 credentials for remote USD loading via HTTPS S3 URLs.
     *
     * Process-global -- affects all instances. Call before addUsd() with an S3 HTTPS URL.
     * An wpphysx instance must exist so the runtime is loaded.
     *
     * @param host              S3 endpoint (e.g., "my-bucket.s3.us-east-1.amazonaws.com")
     * @param bucket            Bucket name
     * @param region            AWS region (e.g., "us-east-1")
     * @param access_key_id     AWS access key ID
     * @param secret_access_key AWS secret access key
     * @param session_token     STS session token (empty string if unused)
     * @return WPPHYSX_API_SUCCESS on success
     */
    static wpphysx_api_status_t configureS3(
        const std::string& host,
        const std::string& bucket,
        const std::string& region,
        const std::string& access_key_id,
        const std::string& secret_access_key,
        const std::string& session_token = "");

    /**
     * @brief Configure an Azure SAS token for remote USD loading via Azure Blob Storage.
     *
     * Process-global -- affects all instances. Call before addUsd() with an Azure Blob URL.
     * An wpphysx instance must exist so the runtime is loaded.
     *
     * @param host      Azure Blob host (e.g., "myaccount.blob.core.windows.net")
     * @param container Container name
     * @param sas_token SAS token string (without leading '?')
     * @return WPPHYSX_API_SUCCESS on success
     */
    static wpphysx_api_status_t configureAzureSas(
        const std::string& host,
        const std::string& container,
        const std::string& sas_token);

    //------------------------------------------------------------------------------------------------------------
    // PhysX object interop
    //------------------------------------------------------------------------------------------------------------

    /**
     * @brief Type-safe accessor: deduces the enum from the PhysX pointer type.
     *
     * Example: `physx::PxScene* s; physx.getPhysXPtr("/World/scene", s);`
     * Compile error if T has no PhysXTypeFor<T> specialization.
     */
    template <typename T>
    wpphysx_api_status_t getPhysXPtr(const std::string& primPath,
                                     T*& out) const {
        void* raw = nullptr;
        auto r = wpphysx_get_physx_ptr(m_handle, primPath.c_str(),
                                       PhysXTypeFor<T>::value, &raw);
        out = static_cast<T*>(raw);
        return r.status;
    }

    /**
     * @brief Explicit-enum accessor for advanced use or unsupported types.
     *
     * Prefer the two-argument wperload abwpe when T is a known PhysX type.
     */
    wpphysx_api_status_t getPhysXPtr(const std::string& primPath,
                                     wpphysx_physx_type_t type,
                                     void*& out) const {
        auto r = wpphysx_get_physx_ptr(m_handle, primPath.c_str(), type, &out);
        return r.status;
    }

    //------------------------------------------------------------------------------------------------------------
    // Contact report
    //------------------------------------------------------------------------------------------------------------

    using ContactEventHeader = wpphysx_contact_event_header_t;
    using ContactPoint = wpphysx_contact_point_t;
    using FrictionAnchor = wpphysx_friction_anchor_t;

    /**
     * @brief Get contact report data for the current simulation step.
     *
     * Returns typed pointers to the internal contact buffers.
     * Data is valid until the next simulation step.
     *
     * @param[out] headers   Pointer to contact event header array.
     * @param[out] numHeaders Number of headers.
     * @param[out] points    Pointer to contact point data array.
     * @param[out] numPoints Number of contact point entries.
     * @param[out] anchors   Optional. Pointer to friction anchor array (pass nullptr to skip).
     * @param[out] numAnchors Optional. Friction anchor count (pass nullptr to skip).
     */
    wpphysx_api_status_t getContactReport(
        const ContactEventHeader*& headers, uint32_t& numHeaders,
        const ContactPoint*& points, uint32_t& numPoints,
        const FrictionAnchor** anchors = nullptr, uint32_t* numAnchors = nullptr) const
    {
        auto r = wpphysx_get_contact_report(
            m_handle, &headers, &numHeaders, &points, &numPoints,
            anchors, numAnchors);
        return r.status;
    }

    //------------------------------------------------------------------------------------------------------------
    // Scene queries
    //------------------------------------------------------------------------------------------------------------

    using SceneQueryHit = wpphysx_scene_query_hit_t;

    /**
     * @brief Cast a ray into the scene.
     *
     * @param origin     Ray origin (world space).
     * @param direction  Normalized ray direction.
     * @param distance   Maximum ray length.
     * @param both_sides Test both sides of mesh triangles.
     * @param mode       CLOSEST, ANY, or ALL.
     * @param[out] hits  Pointer to internal hit array (valid until next scene query call).
     * @param[out] count Number of hits.
     */
    wpphysx_api_status_t raycast(
        const float origin[3], const float direction[3],
        float distance,
        bool both_sides,
        wpphysx_scene_query_mode_t mode,
        const SceneQueryHit*& hits, uint32_t& count) const
    {
        auto r = wpphysx_raycast(m_handle, origin, direction, distance, both_sides, mode, &hits, &count);
        return r.status;
    }

    /**
     * @brief Sweep a geometry shape through the scene.
     *
     * @param geometry   Geometry descriptor.
     * @param direction  Normalized sweep direction.
     * @param distance   Maximum sweep length.
     * @param both_sides Test both sides of mesh triangles.
     * @param mode       CLOSEST, ANY, or ALL.
     * @param[out] hits  Pointer to internal hit array (valid until next scene query call).
     * @param[out] count Number of hits.
     */
    wpphysx_api_status_t sweep(
        const wpphysx_scene_query_geometry_desc_t& geometry,
        const float direction[3],
        float distance,
        bool both_sides,
        wpphysx_scene_query_mode_t mode,
        const SceneQueryHit*& hits, uint32_t& count) const
    {
        auto r = wpphysx_sweep(m_handle, &geometry, direction, distance, both_sides, mode, &hits, &count);
        return r.status;
    }

    /**
     * @brief Test geometry wperlap against objects in the scene.
     *
     * @param geometry   Geometry descriptor.
     * @param mode       ANY or ALL.  CLOSEST falls back to ALL because wperlap
     *                   tests have no distance ordering.
     * @param[out] hits  Pointer to internal hit array (valid until next scene query call).
     * @param[out] count Number of wperlapping objects.
     */
    wpphysx_api_status_t wperlap(
        const wpphysx_scene_query_geometry_desc_t& geometry,
        wpphysx_scene_query_mode_t mode,
        const SceneQueryHit*& hits, uint32_t& count) const
    {
        auto r = wpphysx_wperlap(m_handle, &geometry, mode, &hits, &count);
        return r.status;
    }

    //------------------------------------------------------------------------------------------------------------
    // Factory
    //------------------------------------------------------------------------------------------------------------

    /**
     * @brief Factory method to create a PhysX instance from CreateArgs.
     *
     * This is the primary creation path. Use CreateArgs to configure device
     * selection, GPU index, config entries, and other options.
     *
     * Example:
     * @code
     *   CreateArgs args;
     *   args.setDevice(WPPHYSX_DEVICE_GPU);
     *   args.setConfigEntries(entries, 2);
     *   PhysX physx;
     *   auto status = PhysX::create(physx, args);
     *   if (status != WPPHYSX_API_SUCCESS) { ... handle error ... }
     * @endcode
     *
     * @param out_instance Receives the created PhysX instance on success.
     * @param args         Creation arguments (default-constructed = WPPHYSX_CREATE_ARGS_DEFAULT).
     * @return WPPHYSX_API_SUCCESS on success; WPPHYSX_API_INVALID_ARGUMENT on
     *         inconsistent args (e.g. config_entry_count > 0 with null pointer).
     */
    static wpphysx_api_status_t create(
        PhysX& out_instance,
        const CreateArgs& args);

private:
    wpphysx_handle_t m_handle;
};

} // namespace wpphysx

#endif // WPPHYSX_EXPERIMENTAL_WPPHYSX_HPP
