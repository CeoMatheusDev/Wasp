// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//


// C-compatible PhysX API

#ifndef WPPHYSX_WPPHYSX_H
#define WPPHYSX_WPPHYSX_H

#include <stdint.h>
#include "wpphysx/wpphysx_export.h"
#include "wpphysx/wpphysx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

    /* General notes 
    * 
    * Version information: See wpphysx_get_version() and wpphysx_get_version_string() below.
    *
    * DLPack Integration:
    *   This API uses DLPack for zero-copy tensor data exchange between the user and the system.
    *   DLPack is a stable, widely-adopted open standard for tensor interoperability.
    *   See dlpack.h for tensor format details.
    * 
    * Return values:
    *   Synchronous functions (blocking calls) return wpphysx_result_t (status).
    *   Asynchronous functions return wpphysx_enqueue_result_t (status, op_index).
    *   On failure, call wpphysx_get_last_error() on the same thread to retrieve the
    *   error message. The returned string is valid until the next wpphysx API call on
    *   that thread.
    * 
    * Stream ordered asynchronous execution:
    *   - Async operations execute in submission order on a single queue
    *   - Results appear as if operations completed serially (sequential consistency)
    *   - Use wpphysx_wait_op() to ensure operations have completed before using results
    *   - If an asynchronous operation fails to enqueue (error returned from the function call),
    *     the returned op index is invalid and cannot be used for synchronization.
    *   - Each op_index is SINGLE-USE: after waiting (via wpphysx_wait_op),
    *     the op_index is consumed and cannot be reused. Concurrent waits on the same op_index from
    *     multiple threads have undefined behavior.
    * 
    * Failure handling:
    *   - If operation N fails, the error is recorded and returned via wpphysx_wait_op()
    *   - The error string will indicate whether subsequent operations will fail or succeed based on the failure of operation N
    *   - and whether the instance is left in a defined state or not.
    * 
    * Memory visibility:
    *   - Writes from operation N are visible to operation N+1
    *   - Independent operations may execute concurrently internally for performance
    *
    * Documentation and skills:
    *   Tutorials, guides, and AI-agent playbooks ship alongside this header.
    *   See SKILLS.md in the package root for a skills index, and README.md
    *   for a quick-start wperview.
    */

    /*--------------------------------------------------*/
    /* Thread Safety */
    /*--------------------------------------------------*/

    /*
     * Thread Safety Guarantees:
     * 
     * Multiple wpphysx instances:
     *   - Fully thread-safe. Different instances can be used from different threads
     *     concurrently without any synchronization.
     * 
     * Single instance, multiple threads:
     *   - Operations are NOT thread-safe for the same instance.
     *   - Use external synchronization if calling from multiple threads.
     * 
     * Data buffer lifetimes:
     *   - User is responsible for ensuring data passed to async operations remains valid and
     *     unmodified until the operation completes (as indicated by wpphysx_wait_op).
     * 
     * CUDA context requirements:
     *   - The SDK manages CUDA contexts internally where needed.
     *   - Users can call wait/sync functions from any thread without manual context management.
     */

    /* Forward declaration: wpstage_instance_t is the opaque wpstage Stage handle.
     * Attach an wpstage instance with wpphysx_attach_stage() to enable
     * orchestration-through-wpstage data flow (control attrs in, poses out).
     * The wpstage library defines this type; wpphysx forward-declares it here
     * so its public header has no source-level dependency on wpstage. */
    struct wpstage_instance_t;

    /**
     * @defgroup wpphysx_instance Instance management
     * Create, configure, and destroy wpphysx instances.
     */

    /**
     * @defgroup wpphysx_settings Global settings
     * Process-wide configuration values affecting all instances.
     */

    /**
     * @defgroup wpphysx_stage Stage management
     * USD stage loading, cloning, and introspection.
     */

    /**
     * @defgroup wpphysx_simulation Simulation
     * Simulation stepping and time control.
     */

    /**
     * @defgroup wpphysx_attribute_binding Attribute bindings
     * Attribute-based read/write APIs and binding lifetime control.
     */

    /**
     * @defgroup wpphysx_tensor_binding Tensor bindings
     * Bulk tensor access APIs for simulation data.
     */

    /**
     * @defgroup wpphysx_stream Stream operations
     * Stream-ordered task submission and synchronization.
     */

    /**
     * @defgroup wpphysx_errors Error handling
     * Destroy error strings and error arrays.
     */

    /**
     * @defgroup wpphysx_deprecated Deprecated APIs
     * Legacy API surface maintained for compatibility.
     */

    /*--------------------------------------------------*/
    /* Creation and destruction operations */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_instance */
    /** @{ */

    /**
     * @brief Create a new wpphysx instance.
     *
     * Initialize create_args with WPPHYSX_CREATE_ARGS_DEFAULT for sensible defaults:
     * @code
     * wpphysx_set_log_level(WPPHYSX_LOG_VERBOSE);  // optional: default is WARNING
     * wpphysx_create_args args = WPPHYSX_CREATE_ARGS_DEFAULT;
     * wpphysx_handle_t handle = WPPHYSX_INVALID_HANDLE;
     * wpphysx_result_t r = wpphysx_create_instance(&args, &handle);
     * @endcode
     *
     * @param create_args Configuration for the wpphysx instance (must not be NULL).
     * @param out_handle [out] wpphysx handle (must not be NULL).
     * @return wpphysx_result_t with status and error info.
     *
     * @pre create_args != NULL, out_handle != NULL.
     * @post On success, *out_handle is a valid handle that must be destroyed with wpphysx_destroy_instance().
     *
     * @par Side Effects
     * Loads runtime components and initializes process-level state.
     *
     * @par Threading
     * Safe to call from any thread. The resulting handle is not thread-safe for concurrent use.
     *
     * @par Ownership
     * Caller owns the instance handle and must destroy it.
     *
     * @par Errors
     * - WPPHYSX_API_INVALID_ARGUMENT on null pointers
     * - WPPHYSX_API_GPU_NOT_AVAILABLE if GPU is required (WPPHYSX_DEVICE_GPU) but unavailable
     * - WPPHYSX_API_ERROR for other initialization failures
     *
     * @warning The device mode (CPU vs GPU) is locked in by the first call in the process.
     *   WPPHYSX_DEVICE_AUTO resolves to an effective mode (CPU or GPU) on first use.
     *   Subsequent calls with a different effective mode will fail with WPPHYSX_API_INVALID_ARGUMENT.
     *   See wpphysx_device_t documentation for details.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_create_instance(const wpphysx_create_args* create_args, wpphysx_handle_t* out_handle);

    /**
     * @brief Register wpphysx USD schema/plugin discwpery paths before runtime initialization.
     *
     * This is intended for applications that share a namespaced OpenUSD runtime between multiple
     * subsystems, such as wpphysx and wprtx. USD's schema registry is populated only once for the
     * process, so every subsystem that contributes schema/plugin paths must publish them before the
     * registry is first consulted, typically before the first USD stage is opened.
     *
     * The function appends wpphysx's bundled USD plugin root to the namespaced USD plugin-path
     * environment variable, `WP_PXR_PLUGINPATH_2511`. It preserves existing entries and does not
     * modify `PXR_PLUGINPATH_NAME`.
     *
     * Notes:
     * - Safe to call before @ref wpphysx_create_instance().
     * - Idempotent; the first successful call performs registration, subsequent calls are no-ops.
     * - Failed calls do not mark registration complete, so callers may fix the installation or
     *   `WPPHYSX_LIB` wperride and retry.
     * - This function does not initialize wpphysx, load USD, acquire Carbonite, or open a stage.
     * - Calling this after USD has already populated its schema registry has no retroactive effect.
     *
     * @return
     * - WPPHYSX_API_SUCCESS if the schema/plugin paths were registered successfully.
     * - WPPHYSX_API_ERROR if registration failed. Use @ref wpphysx_get_last_error() for details.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_register_schema_paths(void);

    /**
     * @brief Destroy an wpphysx instance and release all associated resources.
     *
     * When the last instance is destroyed, performs full framework teardown:
     * stops background threads, unloads all plugins in dependency order, and
     * releases the framework.  This prevents crashes from non-deterministic
     * DLL/SO unload at process exit.
     *
     * @param handle wpphysx handle to destroy.
     * @return wpphysx_result_t with status and error info.
     *
     * @pre handle must be a valid instance handle.
     * @post The handle is invalid and must not be reused.
     *
     * @par Side Effects
     * Releases internal resources, plugins, and cached data for this instance.
     * On last instance, tears down the Carbonite framework if wpphysx owns it.
     *
     * @par Threading
     * Do not destroy an instance while it is in use on other threads.
     *
     * @par Ownership
     * After destruction, any bindings created by this instance are invalid.
     *
     * @par Errors
     * - WPPHYSX_API_ERROR if destruction fails. No error string is returned; consult logs.
     *
     * @code
     * wpphysx_destroy_instance(handle);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_destroy_instance(wpphysx_handle_t handle);

    /** @} */

    /*--------------------------------------------------*/
    /* Version information (runtime)                    */
    /*--------------------------------------------------*/

    /** @defgroup wpphysx_version Version information */
    /** @{ */

    /**
     * @brief Get runtime version of the library.
     *
     * Useful for checking ABI compatibility between headers and shared library.
     * For compile-time version macros, include `wpphysx/version.h`.
     *
     * @param out_major [out] Major version (must not be NULL)
     * @param out_minor [out] Minor version (must not be NULL)
     * @param out_patch [out] Patch version (must not be NULL)
     */
    WPPHYSX_API void wpphysx_get_version(
        uint32_t* out_major,
        uint32_t* out_minor,
        uint32_t* out_patch
    );

    /**
     * @brief Get version as string (e.g., "0.1.0").
     *
     * @return Version string with static storage duration (valid for lifetime of process, do not free).
     */
    WPPHYSX_API const char* wpphysx_get_version_string(void);

    /** @} */


    /*--------------------------------------------------*/
    /* Typed global config (process-wide)               */
    /*--------------------------------------------------*/

    /** @defgroup wpphysx_config Typed global config */
    /** @addtogroup wpphysx_config */
    /** @{ */

    /**
     * @brief Set a typed global config entry at runtime (process-global).
     *
     * IMPORTANT: Config is PROCESS-GLOBAL. Changes affect all wpphysx instances
     * in the current process. Configure before creating instances or loading USD
     * for predictable behavior.
     *
     * Use the builder functions in wpphysx_config.h for convenient construction:
     * @code
     * #include "wpphysx/wpphysx_config.h"
     * wpphysx_set_global_config(wpphysx_config_entry_num_threads(4));
     * wpphysx_set_global_config(wpphysx_config_entry_disable_contact_processing(true));
     * // Escape hatch for arbitrary Carbonite paths:
     * wpphysx_set_global_config(wpphysx_config_entry_carbonite(
     *     WPPHYSX_LITERAL("/physics/fabricUpdateVelocities"), WPPHYSX_LITERAL("true")));
     * @endcode
     *
     * @param entry Typed config entry to apply.
     * @return wpphysx_result_t with status and error info.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_set_global_config(wpphysx_config_entry_t entry);

    /**
     * @brief Get a boolean config value.
     * @param key Boolean config key.
     * @param out_value [out] Current value.
     * @return wpphysx_result_t with status and error info.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_global_config_bool(
        wpphysx_config_bool_t key, bool* out_value);

    /**
     * @brief Get an int32 config value.
     * @param key Int32 config key.
     * @param out_value [out] Current value.
     * @return wpphysx_result_t with status and error info.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_global_config_int32(
        wpphysx_config_int32_t key, int32_t* out_value);

    /**
     * @brief Get a float config value.
     * @param key Float config key.
     * @param out_value [out] Current value.
     * @return wpphysx_result_t with status and error info.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_global_config_float(
        wpphysx_config_float_t key, float* out_value);

    /**
     * @brief Get a string config value into a user-prwpided buffer.
     * @param key String config key.
     * @param value_out [in/out] String with pre-allocated buffer (ptr+length).
     * @param out_required_size [out] Required buffer size including null terminator.
     * @return wpphysx_result_t with status and error info.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_global_config_string(
        wpphysx_config_string_t key, wpphysx_string_t* value_out, size_t* out_required_size);

    /** @} */

    /*--------------------------------------------------*/
    /* Remote storage credentials (process-wide)        */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_settings */
    /** @{ */

    /**
     * @brief Configure S3 credentials for remote USD loading via HTTPS S3 URLs.
     *
     * Credentials are process-global and take effect immediately for all
     * wpphysx instances. Call before wpphysx_add_usd() with an S3 HTTPS URL.
     *
     * Requires that an wpphysx instance has been created (the remote-loading
     * runtime is initialized automatically during instance creation).
     *
     * @param host              S3 endpoint host (e.g., "my-bucket.s3.us-east-1.amazonaws.com"). Required.
     * @param bucket            S3 bucket name. Required.
     * @param region            AWS region (e.g., "us-east-1"). Required.
     * @param access_key_id     AWS access key ID. Required.
     * @param secret_access_key AWS secret access key. Required.
     * @param session_token     STS session token. Optional (NULL if not using temporary credentials).
     * @return wpphysx_result_t with status and error info.
     *
     * @pre An wpphysx instance must have been created (so the runtime is loaded).
     * @post S3 credentials are configured for the process.
     *
     * @par Side Effects
     * Configures S3 settings for the entire process.
     *
     * @par Threading
     * Thread-safe (serialized internally).
     *
     * @par Errors
     * - WPPHYSX_API_INVALID_ARGUMENT if required parameters are NULL or empty.
     * - WPPHYSX_API_ERROR if the remote-loading runtime is unavailable or the call fails.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_configure_s3(
        const char* host,
        const char* bucket,
        const char* region,
        const char* access_key_id,
        const char* secret_access_key,
        const char* session_token
    );

    /**
     * @brief Configure an Azure SAS token for remote USD loading via Azure Blob Storage.
     *
     * Credentials are process-global and take effect immediately for all
     * wpphysx instances. Call before wpphysx_add_usd() with an Azure Blob URL.
     *
     * Requires that an wpphysx instance has been created (the remote-loading
     * runtime is initialized automatically during instance creation).
     *
     * @param host      Azure Blob host (e.g., "myaccount.blob.core.windows.net"). Required.
     * @param container Azure container name. Required.
     * @param sas_token SAS token string (without leading '?'). Required.
     * @return wpphysx_result_t with status and error info.
     *
     * @pre An wpphysx instance must have been created (so the runtime is loaded).
     * @post Azure SAS token is configured for the process.
     *
     * @par Side Effects
     * Configures Azure settings for the entire process.
     *
     * @par Threading
     * Thread-safe (serialized internally).
     *
     * @par Errors
     * - WPPHYSX_API_INVALID_ARGUMENT if required parameters are NULL or empty.
     * - WPPHYSX_API_ERROR if the remote-loading runtime is unavailable or the call fails.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_configure_azure_sas(
        const char* host,
        const char* container,
        const char* sas_token
    );

    /** @} */

    /*--------------------------------------------------*/
    /* Stage building and introspection operations      */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_stage */
    /** @{ */

    /*
    * Enqueue an asynchronous operation to add a USD file to the runtime stage representation.
    * @param handle wpphysx instance
    * @param usd_file_path Path to the USD file to add
    * @param path_prefix Prefix path that will be added to all paths in the USD file.
    *                    This is useful when adding multiple USD files, so that the
    *                    prims in each USD file have unique, known paths.
    *                    If a combined prefix path and prim path inside the loaded USD file already exists,
    *                    an error will be returned and the USD file will not be added.
    *                    Can be empty string for no prefix.
    * @param out_usd_handle [out] Handle to the added USD file to be used with remwpe_usd
    * @return wpphysx_enqueue_result_t with status, error, and operation index
    * @note We currently only support one USD file per instance, and no path_prefix is supported.
    *
    * @pre handle must be a valid instance handle.
    * @pre usd_file_path must point to an existing USD file.
    * @post On success, the USD is enqueued for load; op_index can be waited on.
    *
    * @par Side Effects
    * Mutates the runtime stage and allocates simulation resources.
    *
    * @par Threading
    * Must not be called concurrently on the same instance without external synchronization.
    *
    * @par Ownership
    * The string arguments are read during the call; caller retains ownership.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
    * - WPPHYSX_API_NOT_IMPLEMENTED for unsupported features
    * - WPPHYSX_API_ERROR for load failures
    *
    * @code
    * wpphysx_usd_handle_t usd = 0;
    * wpphysx_enqueue_result_t r = wpphysx_add_usd(handle, wpphysx_cstr("scene.usda"),
    *                                              wpphysx_cstr(""), &usd);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_add_usd(wpphysx_handle_t handle,
                                                                 wpphysx_string_t usd_file_path,
                                                                 wpphysx_string_t path_prefix,
                                                                 wpphysx_usd_handle_t* out_usd_handle);

    /*
    * Enqueue an asynchronous operation to remwpe a prior added USD file from the runtime stage representation.
    * All prims added to the stage during wpphysx_add_usd() will be remwped from the stage.
    * @param handle wpphysx instance
    * @param usd_handle Handle obtained from add_usd to identify the USD file to remwpe
    * @return wpphysx_enqueue_result_t with status, error, and operation index
    *
    * @pre handle and usd_handle must be valid.
    * @post USD data is remwped from the runtime stage when the op completes.
    *
    * @par Side Effects
    * Releases stage data and simulation resources for the USD subtree.
    *
    * @par Ownership
    * usd_handle becomes invalid after remwpal completes.
    *
    * @par Errors
    * - WPPHYSX_API_NOT_FOUND if usd_handle is unknown
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_enqueue_result_t r = wpphysx_remwpe_usd(handle, usd_handle);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_remwpe_usd(wpphysx_handle_t handle,
                                                                    wpphysx_usd_handle_t usd_handle);

    /*
    * Enqueue an asynchronous operation to reset the runtime stage representation to an empty stage.
    * All prims added to the stage during wpphysx_add_usd() will be remwped from the stage, corresponding handles to these added USD files will be invalidated.
    * Settings and other configuration not present in the stage will persist.
    * @param handle wpphysx instance
    * @return wpphysx_enqueue_result_t with status, error, and operation index
    *
    * @pre handle must be a valid instance handle.
    * @post Stage is cleared when the op completes; all USD handles are invalidated.
    *
    * @par Side Effects
    * Clears the runtime stage and associated simulation state.
    *
    * @par Errors
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_enqueue_result_t r = wpphysx_reset(handle);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_reset(wpphysx_handle_t handle);

    /**
    * @brief Get the USD stage ID for the currently loaded stage.
    * 
    * Returns the internal USD stage identifier for the stage attached to this wpphysx instance.
    * This can be used to correlate PhysX instances with USD stages in multi-stage scenarios.
    *
    * @note This is a synchronous operation. Use wpphysx_wait_op(handle, result.op_index, ...)
    *       to wait in case add_usd / remwpe_usd / reset are enqueued before this operation.
    * 
    * @param handle The wpphysx instance
    * @param out_stage_id Pointer to receive the stage ID (must not be NULL)
    * @return wpphysx_result_t with status and error info
    *
    * @pre handle and out_stage_id must be valid.
    * @post out_stage_id contains the current stage ID on success.
    *
    * @par Side Effects
    * None.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT for null out_stage_id
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * int64_t stage_id = 0;
    * wpphysx_get_stage_id(handle, &stage_id);
    * @endcode
    */
    WPPHYSX_API wpphysx_result_t wpphysx_get_stage_id(wpphysx_handle_t handle, int64_t* out_stage_id);

    /**
    * @brief Attach an wpstage Stage as the orchestration data surface.
    *
    * Once attached, wpphysx_step() pulls dirty control attributes from the
    * Stage (drive:force, drive:velocity, drive:position_target, physics:mass,
    * physics:gravityMagnitude, physics:gravityDirection) before integrating,
    * and publishes xformOp:transform (per-rigid-body, per-articulation-link)
    * to the Stage after integrating. Applications then write data only to
    * wpstage; wpphysx tensor bindings remain available as a perf escape hatch
    * for callers that need direct control.
    *
    * The attachment is init-style -- call once per instance, before any
    * wpphysx_step(). Replacing the attached Stage requires
    * wpphysx_detach_stage() first.
    *
    * Interest registration is eager (this call subscribes to the dispatch
    * table's input attributes), but output-buffer registration (e.g. for
    * the xformOp:transform pose channel) is deferred to the first
    * wpphysx_step() that observes a non-empty rigid-body set: the prim
    * list isn't known at attach time, so the bridge registers the buffer
    * lazily once the pose binding has resolved its prims. Steps issued
    * before any rigid bodies exist on the Stage are no-ops on the publish
    * side and re-attempt initialisation on the next step. wpphysx_detach_stage()
    * still tears down whatever was registered.
    *
    * @param handle wpphysx instance handle.
    * @param stage Opaque wpstage_instance_t pointer (caller-owned).
    *
    * @pre handle is valid; wpphysx is not already attached to a Stage; stage
    *      is non-null.
    * @pre stage outlives the attachment -- caller must call
    *      wpphysx_detach_stage() before destroying the Stage.
    * @post On success, subsequent wpphysx_step() calls observe Stage writes
    *       through the registered interest set.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT if stage is null
    * - WPPHYSX_API_ERROR if already attached, or interest registration fails
    *
    * @code
    * wpstage_instance_t* stage = ...;
    * wpphysx_result_t r = wpphysx_attach_stage(handle, stage);
    * @endcode
    */
    WPPHYSX_API wpphysx_result_t wpphysx_attach_stage(wpphysx_handle_t handle,
                                                       struct wpstage_instance_t* stage);

    /**
    * @brief Detach the currently-attached wpstage Stage.
    *
    * Idempotent: calling on an unattached instance is a no-op success.
    * Clears registered interests and any output-buffer registrations, so a
    * subsequent wpphysx_attach_stage() to a different Stage starts clean.
    * After detach, wpphysx_step() reverts to the unattached behaviour
    * (tensor bindings still work; no auto-pull from wpstage).
    *
    * @param handle wpphysx instance handle.
    *
    * @pre handle is valid.
    * @post On success, wpphysx is unattached.
    *
    * @par Errors
    * - WPPHYSX_API_ERROR for internal failures
    */
    WPPHYSX_API wpphysx_result_t wpphysx_detach_stage(wpphysx_handle_t handle);

    /**
    * @brief Enqueue an asynchronous operation to clone the subtree under the source path to
    * one or more target paths in the runtime stage representation (internal representation only, USD untouched).
    * The source path must exist in the stage.
    * The target paths must not already exist in the stage.
    *
    * Clones are created in the internal representation only (USD file will not be modified)
    * and immediately participate in physics simulation.
    * This is optimized for RL training scenarios with mass replication (1000s of instances).
    *
    * @note When an wpstage Stage is attached via @ref wpphysx_attach_stage(), the canonical
    *       user-facing clone path is `wpstage_clone_subtree()` on the attached Stage; the
    *       WpstageBridge consumes the resulting clone events during `wpphysx_step()` and
    *       drives PhysX-side replication via the same clone plugin this entrypoint uses.
    *       This direct entrypoint remains supported for standalone callers (no wpstage
    *       attached) and for callers that need the async multi-target convenience.
    *
    * @note Collision isolation between clones (e.g., preventing clones in env1 from colliding with
    *       clones in env2) is configured through USD scene properties (collision groups, filtering)
    *       rather than through clone API parameters. Set up collision filtering in your USD scene
    *       before cloning if you need isolated parallel environments.
    *
    * @param handle PhysX instance handle
    * @param source_path_in_usd Path to the source subtree to clone (must exist)
    * @param target_paths Array of target paths to clone to (must not exist)
    * @param num_target_paths Number of target paths to clone to
    * @param parent_transforms  World-space placement for each cloned
    *        environment's parent Xform prim.  Flat array of
    *        [num_target_paths x 7] floats: (px, py, pz, qx, qy, qz, qw) per
    *        target -- position followed by quaternion rotation.  Quaternion
    *        convention: imaginary-first, matching the tensor binding pose
    *        format (WPPHYSX_TENSOR_RIGID_BODY_POSE_F32).
    *        Identity rotation = (0, 0, 0, 1).
    *        Pass NULL to place all parent prims at identity (use it when you don't care about
    *        spatial separation).
    *
    * @return wpphysx_enqueue_result_t with status, error, and operation index for the clone
    *
    * @note This is an asynchronous operation. Use wpphysx_wait_op(handle, result.op_index, ...)
    *       to wait for completion before using the cloned objects outside of the stream operations.
    *
    * @pre handle must be valid.
    * @pre source_path_in_usd must exist; target_paths must be valid and unique.
    * @pre Must be called **before** warmup_gpu() or the first simulate() call.
    *      Cloning after GPU warmup may reallocate GPU buffers and corrupt
    *      already-initialised state.  A warning is logged if this order is violated.
    * @post Clone is visible in the runtime stage once the op completes.
    *
    * @par Side Effects
    * Adds new runtime-stage prims for each target path.
    *
    * @par Ownership
    * The target_paths array is read during the call; caller retains ownership.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
    * - WPPHYSX_API_NOT_FOUND if source path does not exist
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_string_t targets[2] = { wpphysx_cstr("/World/env1"), wpphysx_cstr("/World/env2") };
    * wpphysx_enqueue_result_t r = wpphysx_clone(handle, wpphysx_cstr("/World/env0"), targets, 2, NULL);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_clone(
        wpphysx_handle_t handle,
        wpphysx_string_t source_path_in_usd,
        wpphysx_string_t* target_paths,
        uint32_t num_target_paths,
        const float* parent_transforms
    );

    /** @} */

    /*--------------------------------------------------*/
    /* Simulation operations */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_simulation */
    /** @{ */

    /*
    * Enqueue an asynchronous physics simulation step.
    * @param handle wpphysx instance
    * @param step_dt Simulation timestep in seconds
    * @param current_time Current time, might be used for time sampled transformations to apply
    * @return wpphysx_enqueue_result_t with status, error, and operation index
    *
    * @pre handle must be a valid instance handle.
    * @post Simulation advances by step_dt when the op completes.
    *
    * @par Side Effects
    * Mutates physics state; may trigger internal events and callbacks.
    *
    * @par Threading
    * Must not be called concurrently on the same instance without external synchronization.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_enqueue_result_t r = wpphysx_step(handle, 1.0f / 60.0f, 0.0f);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_step(wpphysx_handle_t handle,
                                                              float step_dt,
                                                              float current_time);

    /**
     * @brief Synchronous step: simulate one physics timestep and wait for
     * completion in a single call.
     *
     * Functionally equivalent to wpphysx_step() followed by
     * wpphysx_wait_all_pending_ops(), but bypasses the async event machinery
     * entirely (mutex acquisitions, operation map insert/lookup/cleanup).
     * This is a measurable performance imprwpement for the common synchronous
     * use case: in IsaacLab RL training at 4096 environments, step_sync saves
     * ~0.2 ms per substep compared to step() + wait_op(), recwpering roughly
     * 5-6% of total throughput.
     *
     * Use this whenever you step and immediately wait for results (i.e. you do
     * not wperlap GPU simulation with CPU work between dispatch and fetch).
     *
     * @param handle  Physics instance handle.
     * @param step_dt  Timestep [s].
     * @param current_time  Current simulation time [s].
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS on success.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_step_sync(wpphysx_handle_t handle,
                                                            float step_dt,
                                                            float current_time);

    /**
     * Run n_steps consecutive physics steps in a single C call.
     * Step i is executed with duration step_dt at simulation time
     * current_time + i * step_dt.  This saves (n_steps-1) ctypes
     * round-trips for workloads that use decimation (one RL step =
     * multiple physics steps).
     *
     * Equivalent to calling wpphysx_step_sync(handle, step_dt, current_time + i * step_dt)
     * for i in [0, n_steps).
     *
     * @param handle       Physics instance handle.
     * @param n_steps      Number of steps to run (must be > 0).
     * @param step_dt      Duration of each step [s].
     * @param current_time Simulation time at the start of the first step [s].
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS on success.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_step_n_sync(wpphysx_handle_t handle,
                                                              int32_t n_steps,
                                                              float step_dt,
                                                              float current_time);

    /**
     * Recompute articulation link transforms from the current articulation
     * generalized coordinates without running a normal simulation step.
     *
     * This is a synchronous kinematic forward-kinematics update. It is useful
     * after writing articulation DOF positions through TensorBindingsAPI and
     * before reading link pose tensors in the same frame.
     *
     * GPU MODE WARNING: On the first GPU kinematic update after loading USD, an
     * automatic warmup simulation step may be performed to initialize PhysX
     * DirectGPU buffers. See @ref wpphysx_gpu_tensor_auto_warmup_note
     * "GPU tensor auto-warmup note".
     *
     * Once GPU warmup is complete, the FK refresh itself does not run collision
     * detection, integration, solver work, or contact generation.
     *
     * @param handle Physics instance handle.
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS on success.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_update_articulations_kinematic(wpphysx_handle_t handle);

    /** @} */


    /*--------------------------------------------------*/
    /* Tensor Binding API                                */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_tensor_binding */
    /** @{ */

    /*
     * The Tensor Binding API prwpides efficient bulk access to physics simulation data.
     * It maps USD prim patterns to typed tensor views, enabling zero-copy data exchange
     * with tensors (PyTorch, NumPy, etc.) via DLPack.
     * 
     * DLPack compatibility:
     *   We vendor the official DLPack header (see dlpack/dlpack.h from github.com/dmlc/dlpack).
     *   When constructing DLTensor structs for read/write calls:
     *   - strides may be NULL to indicate C-contiguous layout, OR
     *     you may set explicit C-contiguous strides. Both are accepted.
     *   - Non-contiguous tensors (e.g. transposed views, sliced views with gaps) are
     *     NOT supported and will be rejected. You can fix this by e.g. calling .contiguous()
     *     on PyTorch tensors first.
     *   - Supported dtypes: float32, int32, uint32, uint8, bool (kDLBool bits=8).
     *   - Supported devices: kDLCPU (CPU mode) and kDLCUDA (GPU mode).
     *
     * Works in both GPU mode (device=WPPHYSX_DEVICE_GPU) and CPU mode (device=WPPHYSX_DEVICE_CPU).
     * Pass DLTensors with matching device type (kDLCUDA for GPU, kDLCPU for CPU).
     * 
     * GPU MODE NOTE: GPU tensor reads require at least one simulation step() after loading USD.
     * This is a PhysX DirectGPU API requirement. Without a warmup step, reads may fail
     * or return stale data. CPU mode does not have this requirement.
     * 
     * Typical workflow (GPU mode):
     *   1. wpphysx_create_instance() with device=WPPHYSX_DEVICE_GPU (default)
     *   2. wpphysx_add_usd(), then wpphysx_wait_op() for completion
     *   3. wpphysx_create_tensor_binding() for each tensor type needed
     *   4. Optional: wpphysx_warmup_gpu() to control when GPU warmup happens
     *      (otherwise it will happen automatically on first tensor read)
     *   5. Main loop: read/write tensors, step, wait
     * 
     * Pattern matching:
     *   Patterns use USD prim path glob syntax:
     *   - Exact path: "/World/robot" - matches single prim
     *   - Wildcard:   "/World/robot*" - matches robot1, robot2, robotArm, etc.
     *   - Nested:     "/World/env[N]/robot" with [N] as wildcard - matches /World/env0/robot, etc.
     */

    /**
     * Create a tensor binding for bulk data access (synchronous).
     * 
     * A tensor binding connects a USD prim pattern (e.g., "/World/robot*") to a
     * tensor type (e.g., WPPHYSX_TENSOR_RIGID_BODY_POSE_F32), enabling efficient
     * bulk read/write of physics data for all matching prims.
     * 
     * If the pattern matches zero prims, the binding is still created successfully
     * with element_count = 0. This allows the scene to be populated later.
     * 
     * Example:
     *   wpphysx_tensor_binding_desc_t desc = {
     *       .pattern = WPPHYSX_LITERAL("/World/robot*"),  // compile-time string literal
     *       .tensor_type = WPPHYSX_TENSOR_RIGID_BODY_POSE_F32
     *   };
     *   wpphysx_create_tensor_binding(handle, &desc, &binding);
     * 
     * @param handle Instance handle
     * @param desc Binding descriptor with pattern and tensor_type
     * @param out_binding_handle [out] Binding handle on success
     * @return wpphysx_result_t (synchronous - completes before returning)
     *
     * @pre handle, desc, and out_binding_handle must be valid.
     * @post Binding handle is valid until explicitly destroyed via wpphysx_destroy_tensor_binding(),
     *       or until the parent instance is destroyed.
     *
     * @par Side Effects
     * Allocates internal binding resources.
     *
     * @par Errors
     * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_tensor_binding_handle_t binding = 0;
     * wpphysx_create_tensor_binding(handle, &desc, &binding);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_create_tensor_binding(
        wpphysx_handle_t handle,
        const wpphysx_tensor_binding_desc_t* desc,
        wpphysx_tensor_binding_handle_t* out_binding_handle);

    /**
     * Destroy a tensor binding and release associated resources (synchronous).
     * 
     * @param handle Instance handle
     * @param binding_handle Binding to destroy
     * @return wpphysx_result_t
     *
     * @pre handle and binding_handle must be valid.
     * @post Binding handle is invalid after call.
     *
     * @par Side Effects
     * Releases internal resources.
     *
     * @par Errors
     * - WPPHYSX_API_NOT_FOUND if binding handle is unknown
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_destroy_tensor_binding(handle, binding);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_destroy_tensor_binding(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle);

    /**
     * Get complete tensor specification for a binding (preferred).
     * 
     * Returns dtype, ndim, and shape needed to allocate a compatible DLTensor.
     * This is the preferred API for constructing DLTensors correctly.
     * 
     * NOTE: wpphysx_tensor_spec_t stores shape in a fixed-size int64[4] for a stable C ABI.
     * Only the first ndim entries are meaningful; the remaining entries are always set to 0.
     *
     * See wpphysx_tensor_type_t documentation for shapes and layouts per tensor type.
     * Layout is always row-major contiguous (C-order). dtype is always float32.
     * 
     * @param handle Instance handle
     * @param binding_handle Tensor binding
     * @param out_spec [out] Full tensor specification
     * @return wpphysx_result_t
     *
     * @pre handle, binding_handle, and out_spec must be valid.
     * @post out_spec is populated with dtype/shape for the binding.
     *
     * @par Side Effects
     * None.
     *
     * @par Errors
     * - WPPHYSX_API_NOT_FOUND if binding handle is unknown
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_tensor_spec_t spec;
     * wpphysx_get_tensor_binding_spec(handle, binding, &spec);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_tensor_binding_spec(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_tensor_spec_t* out_spec);

    /**
     * @anchor wpphysx_gpu_tensor_auto_warmup_note
     * @par GPU tensor auto-warmup note
     * In GPU mode, the first tensor read or write after loading USD may perform an
     * automatic warmup simulation step to initialize PhysX DirectGPU buffers.
     *
     * The warmup is a real physics step that advances simulation time by a minimal
     * timestep (~1ns). Physics state may change infinitesimally; this is not a dry run.
     *
     * For deterministic behavior, explicitly control warmup timing by loading USD,
     * waiting for completion, then calling wpphysx_warmup_gpu() before the first
     * tensor read or write. If you want the first observed state change to happen
     * under your chosen timestep instead, call wpphysx_step() explicitly with that dt.
     *
     * Because warmup is a real simulation step, a true "pre-warmup" GPU tensor state
     * cannot be observed. Calling wpphysx_warmup_gpu() explicitly only makes the timing
     * of that unavoidable step predictable.
     */

    /**
     * Read data from simulation into a user-prwpided DLTensor (synchronous).
     * 
     * GPU MODE WARNING: On the first GPU tensor read after loading USD, an automatic
     * warmup simulation step may be performed to initialize PhysX DirectGPU buffers.
     * See @ref wpphysx_gpu_tensor_auto_warmup_note "GPU tensor auto-warmup note".
     * 
     * DLTensor requirements:
     *   - MUST be pre-allocated with correct shape (use wpphysx_get_tensor_binding_spec())
     *   - dtype must be float32 (kDLFloat, 32 bits, 1 lane)
     *   - device must match the instance (CPU: kDLCPU, GPU: kDLCUDA)
     *   - layout must be contiguous row-major (C-order)
     * 
     * This is a blocking call that completes before returning.
     * 
     * @param handle Instance handle
     * @param binding_handle Tensor binding
     * @param dst_tensor Pre-allocated DLTensor with shape from wpphysx_get_tensor_binding_spec()
     * @return wpphysx_result_t
     *
     * @pre handle and binding_handle must be valid.
     * @pre dst_tensor must be pre-allocated and match spec (dtype/shape/device).
     * @post dst_tensor is filled with simulation data on success.
     *
     * @par Side Effects
     * May trigger GPU warmup on first read in GPU mode.
     *
     * @par Ownership
     * Caller owns dst_tensor memory.
     *
     * @par Errors
     * - WPPHYSX_API_DEVICE_MISMATCH if tensor device is incompatible
     * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_read_tensor_binding(handle, binding, &tensor);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_read_tensor_binding(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        DLTensor* dst_tensor);

    /**
     * Explicitly initialize GPU buffers (optional, synchronous).
     * 
     * In GPU mode, PhysX DirectGPU buffers need one simulation step to initialize.
     * This is normally done automatically on the first tensor read (auto-warmup).
     * 
     * IMPORTANT: The warmup performs a real physics simulation step with a minimal
     * timestep (~1ns). While the effect is negligible, this means:
     *   - Simulation state is advanced (positions may change infinitesimally)
     *   - This is NOT a "dry run" - it mutates physics state
     *   - For deterministic initial conditions, call this before reading initial state
     * 
     * Call this function explicitly if you want to:
     *   - Control exactly when the warmup latency occurs
     *   - Avoid a latency spike on the first tensor read
     *   - Verify GPU initialization succeeded before starting your main loop
     *   - Ensure deterministic behavior by controlling when state mutation happens
     * 
     * This function is idempotent - calling it multiple times has no effect after
     * the first successful call (per stage). In CPU mode, this is a no-op.
     * 
     * Note: Warmup state is reset when the stage changes (e.g., after reset() or
     * loading a new USD file). The next tensor read will trigger warmup again.
     * 
     * @param handle Instance handle
     * @return wpphysx_result_t
     *
     * @pre handle must be valid.
     * @post GPU warmup completed for the active stage (if in GPU mode).
     *
     * @par Side Effects
     * Advances simulation by a minimal timestep in GPU mode.
     *
     * @par Errors
     * - WPPHYSX_API_GPU_NOT_AVAILABLE if GPU initialization fails
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_warmup_gpu(handle);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_warmup_gpu(wpphysx_handle_t handle);

    /**
     * Write data from a user-prwpided DLTensor into the simulation (synchronous).
     * 
     * Not all tensor types are writable:
     * - RIGID_BODY_FORCE_F32, RIGID_BODY_WRENCH_F32, ARTICULATION_LINK_WRENCH_F32 are WRITE-ONLY
     *   (external control inputs applied each step; reading them returns an error).
     * - RIGID_BODY_ACCELERATION_F32, RIGID_BODY_INV_MASS_F32, RIGID_BODY_INV_INERTIA_F32
     *   are READ-ONLY.
     * - ARTICULATION_LINK_POSE_F32, ARTICULATION_LINK_VELOCITY_F32, ARTICULATION_LINK_ACCELERATION_F32
     *   are READ-ONLY (no setter for individual link state).
     * - Dynamics query tensors (JACOBIAN, MASS_MATRIX, CORIOLIS_AND_CENTRIFUGAL_FORCE, GRAVITY_FORCE,
     *   LINK_INCOMING_JOINT_FORCE, DOF_PROJECTED_JOINT_FORCE, BODY_INV_MASS, BODY_INV_INERTIA)
     *   are READ-ONLY.
     * - DOF_ACTUATION_FORCE_F32 is read-write (not write-only).
     * See wpphysx_tensor_type_t documentation for shapes, layouts, and read/write semantics.
     *
     * GPU MODE WARNING: On the first GPU tensor write after loading USD, an automatic
     * warmup simulation step may be performed to initialize PhysX DirectGPU buffers.
     * See @ref wpphysx_gpu_tensor_auto_warmup_note "GPU tensor auto-warmup note".
     * 
     * This is a blocking call that completes before returning.
     * 
     * @param handle Instance handle
     * @param binding_handle Tensor binding
     * @param src_tensor User tensor with data to write (must match wpphysx_get_tensor_binding_spec())
     * @param index_tensor Optional int32[K] indices for subset write. NULL = write all.
     *   - When index_tensor != NULL: src_tensor must still have full shape [N, ...] matching the binding spec.
     *     Only the rows specified by index_tensor are written; other rows in src_tensor are ignored.
     *   - Indices are 0-based into the first dimension N of the binding, and must satisfy 0 <= idx < N.
     *   - K (index count) must satisfy K <= N.
     * @return wpphysx_result_t
     *
     * @pre handle and binding_handle must be valid.
     * @pre src_tensor must match dtype/shape/device.
     * @post Simulation state is updated with new values.
     *
     * @par Side Effects
     * Writes control or state data into the simulation.
     *
     * @par Ownership
     * Caller owns src_tensor and index_tensor memory.
     *
     * @par Errors
     * - WPPHYSX_API_DEVICE_MISMATCH if tensor device is incompatible
     * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_write_tensor_binding(handle, binding, &tensor, NULL);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_write_tensor_binding(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        const DLTensor* src_tensor,
        const DLTensor* index_tensor);

    /**
     * Write data from a user-prwpided DLTensor into the simulation using a binary mask (synchronous).
     *
     * Only elements where mask[i] != 0 are written; other elements are left unchanged.
     * This is the mask-based alternative to indexed writes via wpphysx_write_tensor_binding.
     *
     * GPU MODE WARNING: On the first GPU tensor write after loading USD, an automatic
     * warmup simulation step may be performed to initialize PhysX DirectGPU buffers.
     * See @ref wpphysx_gpu_tensor_auto_warmup_note "GPU tensor auto-warmup note".
     *
     * @note There is intentionally no corresponding read_masked function. Reads always return
     *   the full [N,...] tensor via wpphysx_read_tensor_binding(); callers that need a subset
     *   can index the result on the host/device side. This write-only mask design matches
     *   other reinforcement-learning physics APIs (e.g. Newton's selectionAPI) where masks
     *   are used to selectively apply actions but observations are always returned in full.
     *
     * This is a blocking call that completes before returning.
     *
     * @param handle Instance handle
     * @param binding_handle Tensor binding
     * @param src_tensor User tensor with data to write. Must be full shape [N, ...] matching
     *   wpphysx_get_tensor_binding_spec(). Must be float32 on matching device.
     * @param mask_tensor Binary mask selecting which elements to update. Must be 1D with shape [N]
     *   where N matches the binding's first dimension. Dtype must be bool (kDLBool, bits=8) or
     *   uint8 (kDLUInt, bits=8). Device must match the binding.
     * @return wpphysx_result_t
     *
     * @pre handle and binding_handle must be valid.
     * @pre src_tensor must match dtype/shape/device of the binding spec.
     * @pre mask_tensor must be 1D uint8/bool with length N on matching device.
     * @post Simulation state is updated for masked elements only.
     *
     * @par Side Effects
     * Writes control or state data into the simulation for selected elements.
     *
     * @par Ownership
     * Caller owns src_tensor and mask_tensor memory.
     *
     * @par Errors
     * - WPPHYSX_API_DEVICE_MISMATCH if tensor device is incompatible
     * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
     * - WPPHYSX_API_ERROR for internal failures
     *
     * @code
     * wpphysx_write_tensor_binding_masked(handle, binding, &tensor, &mask);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_write_tensor_binding_masked(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        const DLTensor* src_tensor,
        const DLTensor* mask_tensor);

    /** @} */

    /*--------------------------------------------------*/
    /* Articulation metadata queries                     */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_tensor_binding */
    /** @{ */

    /**
     * @brief Get all scalar topology metadata for an articulation binding in one call.
     *
     * Fills out_metadata with dof_count, body_count, joint_count, fixed_tendon_count,
     * spatial_tendon_count, and is_fixed_base.  All values are stable for the binding
     * lifetime; cache the result if calling more than once.
     *
     * **Homogeneous topology requirement**: all articulations cwpered by this binding
     * must have the same topology (same dof_count, body_count, joint_count, etc.).
     * This is a fundamental constraint of the native tensor backend -- tensor shapes are fixed at
     * binding creation time.  If you need to work with articulations of different sizes
     * (e.g. a 7-DOF arm and a 30-DOF humanoid), create a separate binding for each.
     *
     * For name arrays (DOF names, body names, joint names) use the corresponding
     * wpphysx_articulation_get_*_names functions.
     *
     * @param handle          Instance handle
     * @param binding_handle  Tensor binding (must be an articulation binding)
     * @param out_metadata    [out] Caller-allocated struct to fill
     * @return wpphysx_result_t
     *
     * @code
     * wpphysx_articulation_metadata_t meta;
     * wpphysx_get_articulation_metadata(handle, binding, &meta);
     * printf("DOFs: %d  Links: %d\n", meta.dof_count, meta.body_count);
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_articulation_metadata(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_articulation_metadata_t* out_metadata);

    /**
     * @brief Get DOF names for the articulation.
     *
     * String pointers remain valid until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param binding_handle Tensor binding (must be an articulation binding)
     * @param out_names [out] Array of wpphysx_string_t to fill
     * @param max_names Capacity of out_names array; set to metadata.dof_count
     *   (from wpphysx_get_articulation_metadata()) to receive all names.
     * @param out_count [out] Actual number of names written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_articulation_get_dof_names(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_string_t* out_names,
        uint32_t max_names,
        uint32_t* out_count);

    /**
     * @brief Get body (link) names for the articulation.
     *
     * String pointers remain valid until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param binding_handle Tensor binding (must be an articulation binding)
     * @param out_names [out] Array of wpphysx_string_t to fill
     * @param max_names Capacity of out_names array; set to metadata.body_count
     *   (from wpphysx_get_articulation_metadata()) to receive all names.
     * @param out_count [out] Actual number of names written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_articulation_get_body_names(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_string_t* out_names,
        uint32_t max_names,
        uint32_t* out_count);

    /**
     * @brief Get joint names for the articulation.
     *
     * String pointers remain valid until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param binding_handle Tensor binding (must be an articulation binding)
     * @param out_names [out] Array of wpphysx_string_t to fill
     * @param max_names Capacity of out_names array; set to metadata.joint_count
     *   (from wpphysx_get_articulation_metadata()) to receive all names.
     * @param out_count [out] Actual number of names written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_articulation_get_joint_names(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_string_t* out_names,
        uint32_t max_names,
        uint32_t* out_count);

    /**
     * @brief Get resolved USD prim paths for a tensor binding.
     *
     * The returned array order matches row order for every `RIGID_BODY_*`
     * tensor read/write on the same binding. For `ARTICULATION_*` tensor
     * bindings, the returned paths are articulation root prim paths in the
     * binding's first-dimension row order. wpphysx owns the returned string
     * storage; string pointers remain valid until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param binding_handle Tensor binding
     * @param out_paths [out] Array of wpphysx_string_t to fill
     * @param max_paths Capacity of out_paths array; must be at least binding
     *   count to receive all paths.
     * @param out_count [out] Actual number of paths written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_tensor_binding_get_prim_paths(
        wpphysx_handle_t handle,
        wpphysx_tensor_binding_handle_t binding_handle,
        wpphysx_string_t* out_paths,
        uint32_t max_paths,
        uint32_t* out_count);

    /** @} */

    /*--------------------------------------------------*/
    /* Contact binding API                               */
    /*--------------------------------------------------*/

    /**
     * @defgroup wpphysx_contact_binding Contact bindings
     *
     * Read-only APIs for querying **aggregate contact force tensors** between
     * sensor and filter bodies. Returns DLPack tensors shaped `[S, 3]` (net
     * forces) or `[S, F, 3]` (force matrix), suitable for RL rewards, safety
     * limits, or force monitoring. GPU-compatible.
     *
     * For tensorized **per-contact-point geometry** (position, normal,
     * separation, force, and friction), use wpphysx_read_contact_data() and
     * wpphysx_read_friction_data(). Use wpphysx_get_contact_report() when you
     * need event headers or raw actor-pair report records.
     *
     * A **sensor** is a set of rigid body prims identified by a USD prim path
     * pattern that you pass to wpphysx_create_contact_binding().  A **filter**
     * is a second set of bodies whose contacts with each sensor you want to
     * measure.  Both are specified as USD prim path patterns; no extra USD
     * authoring or physics schema is required beyond the rigid bodies themselves.
     *
     * **Lifecycle and read timing**
     *
     * A contact binding must be created *before* the first simulation step whose
     * contacts you want to observe.  After creation it registers sensors inside
     * the PhysX contact-report callback; no contact data exists until at least
     * one `wpphysx_step()` has completed.
     *
     * - Call contact binding read functions *after* `wpphysx_step()`.
     * - Reads reflect the contacts accumulated during the **last completed
     *   simulation step**.
     * - Calling a read function before any simulation step returns all-zero
     *   output tensors (no contacts have been reported yet).
     * - The `dt` for impulse-to-force conversion (`force = impulse / dt`) is
     *   automatically taken from the last `wpphysx_step()` call; you do not
     *   need to pass it explicitly.
     *
     * **Why a separate binding type (not tensor binding)**
     *
     * Contact data has a fundamentally different shape and semantics from
     * articulation/rigid-body tensors:
     * - Shape is `[S, F, 3]` (sensor x filter x xyz), determined at binding
     *   creation time for aggregate force matrices, plus flat detailed contact
     *   buffers indexed by `[S, F]` count/start-index tensors.
     * - Contact binding is read-only; there is no write path.
     * - Internally it uses the PhysX contact-report callback rather than
     *   DirectGPU buffers, so sharing a handle type with tensor binding would
     *   misrepresent the lifetime and threading model.
     */

    /** @addtogroup wpphysx_contact_binding */
    /** @{ */

    /**
     * @brief Create a contact binding for reading net contact forces and force matrices.
     *
     * @param handle Instance handle
     * @param sensor_patterns Array of USD prim path patterns matching sensor bodies
     * @param sensor_patterns_count Number of sensor patterns
     * @param filter_patterns Flat array of filter prim path patterns. All sensors must
     *   have the same number of filters. Total length = sensor_patterns_count * filters_per_sensor.
     *   Pass NULL with filters_per_sensor=0 for unfiltered contacts.
     * @param filters_per_sensor Number of filter patterns per sensor (same for all sensors)
     * @param max_contact_data_count Max detailed contact/friction entries to track.
     *   Set this to a positive value before using wpphysx_read_contact_data()
     *   or wpphysx_read_friction_data(). Detailed reads also require
     *   filters_per_sensor > 0. Aggregate net-force reads do not need detailed
     *   contact capacity or filters.
     * @param out_handle [out] Contact binding handle
     * @return wpphysx_result_t
     *
     * @post Binding handle is valid until explicitly destroyed via wpphysx_destroy_contact_binding(),
     *       or until the parent instance is destroyed.
     *
     * @code
     * // Track contacts on the robot end-effector against the box obstacle.
     * wpphysx_string_t sensors[]  = { wpphysx_cstr("/World/robot_0/ee") };
     * wpphysx_string_t filters[]  = { wpphysx_cstr("/World/obstacles/box") };
     * wpphysx_contact_binding_handle_t cb;
     * wpphysx_create_contact_binding(
     *     handle,
     *     sensors, 1,          // 1 sensor pattern
     *     filters, 1,          // 1 filter pattern per sensor
     *     256,                 // max raw contact pairs
     *     &cb);
     * // After wpphysx_step():
     * // - net forces  tensor shape: [S, 3]   (S = matched sensor count)
     * // - force matrix tensor shape: [S, F, 3] (F = matched filter count per sensor)
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_create_contact_binding(
        wpphysx_handle_t handle,
        const wpphysx_string_t* sensor_patterns,
        uint32_t sensor_patterns_count,
        const wpphysx_string_t* filter_patterns,
        uint32_t filters_per_sensor,
        uint32_t max_contact_data_count,
        wpphysx_contact_binding_handle_t* out_handle);

    /**
     * @brief Destroy a contact binding.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding to destroy
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_destroy_contact_binding(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle);

    /**
     * @brief Query contact view dimensions.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param out_sensor_count [out] Number of sensor bodies matched
     * @param out_filter_count [out] Number of filter bodies per sensor
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_contact_binding_spec(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        int32_t* out_sensor_count,
        int32_t* out_filter_count);

    /**
     * @brief Get resolved sensor USD prim paths for a contact binding.
     *
     * The returned array order matches row order for contact binding reads.
     * wpphysx owns the returned string storage; string pointers remain valid
     * until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param out_paths [out] Array of wpphysx_string_t to fill
     * @param max_paths Capacity of out_paths array; must be at least
     *   sensor_count to receive all sensor paths.
     * @param out_count [out] Actual number of paths written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_contact_binding_get_sensor_paths(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        wpphysx_string_t* out_paths,
        uint32_t max_paths,
        uint32_t* out_count);

    /**
     * @brief Get resolved filter USD prim paths for a contact binding.
     *
     * Paths are returned in row-major `[sensor, filter]` order with total
     * count `sensor_count * filter_count`. wpphysx owns the returned string
     * storage; string pointers remain valid until the binding is destroyed.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param out_paths [out] Array of wpphysx_string_t to fill
     * @param max_paths Capacity of out_paths array; must be at least
     *   sensor_count * filter_count to receive all filter paths.
     * @param out_count [out] Actual number of paths written
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_contact_binding_get_filter_paths(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        wpphysx_string_t* out_paths,
        uint32_t max_paths,
        uint32_t* out_count);

    /**
     * @brief Query detailed contact/friction flat-buffer capacity.
     *
     * This is the C dimension for `wpphysx_read_contact_data()` and
     * `wpphysx_read_friction_data()` flat buffers. Allocate force/separation
     * buffers as `[C, 1]`, point/normal/friction buffers as `[C, 3]`, and
     * count/start-index buffers as `[S, F]`, where `C` is this value and
     * `S`, `F` come from `wpphysx_get_contact_binding_spec()`.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param out_max_contact_data_count [out] Max detailed contact/friction entries
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_contact_binding_capacity(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        uint32_t* out_max_contact_data_count);

    /**
     * @brief Read net contact forces. dst shape: [S, 3] where S = sensor_count.
     *
     * The dt for impulse-to-force conversion is taken automatically from the
     * last wpphysx_step() call.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param dst_tensor Pre-allocated DLTensor with shape [S, 3]
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_read_contact_net_forces(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        DLTensor* dst_tensor);

    /**
     * @brief Read contact force matrix. dst shape: [S, F, 3].
     *
     * The dt for impulse-to-force conversion is taken automatically from the
     * last wpphysx_step() call.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param dst_tensor Pre-allocated DLTensor with shape [S, F, 3]
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_read_contact_force_matrix(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        DLTensor* dst_tensor);

    /**
     * @brief Read detailed contact data into flat buffers.
     *
     * Required shapes:
     * - contact_force_tensor: `[C, 1]` float32
     * - contact_point_tensor: `[C, 3]` float32
     * - contact_normal_tensor: `[C, 3]` float32
     * - contact_separation_tensor: `[C, 1]` float32
     * - contact_count_tensor: `[S, F]` int32 or uint32
     * - contact_start_indices_tensor: `[S, F]` int32 or uint32
     *
     * `C` is `wpphysx_get_contact_binding_capacity()`, `S` is sensor_count,
     * and `F` is filter_count. For each `(sensor, filter)` pair, the valid
     * detailed contact slice is:
     * `start = start_indices[s, f]`, `count = counts[s, f]`,
     * `data[start : start + count]`.
     * `C` and `F` must be positive; pass a positive max_contact_data_count
     * and filters_per_sensor > 0 when creating the binding. Count and
     * start-index tensors may be int32 or uint32.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param contact_force_tensor Pre-allocated contact normal force magnitudes
     * @param contact_point_tensor Pre-allocated world-frame contact points
     * @param contact_normal_tensor Pre-allocated world-frame contact normals
     * @param contact_separation_tensor Pre-allocated contact separations
     * @param contact_count_tensor Pre-allocated count matrix
     * @param contact_start_indices_tensor Pre-allocated start-index matrix
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_read_contact_data(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        DLTensor* contact_force_tensor,
        DLTensor* contact_point_tensor,
        DLTensor* contact_normal_tensor,
        DLTensor* contact_separation_tensor,
        DLTensor* contact_count_tensor,
        DLTensor* contact_start_indices_tensor);

    /**
     * @brief Read detailed friction data into flat buffers.
     *
     * Required shapes:
     * - friction_force_tensor: `[C, 3]` float32
     * - friction_point_tensor: `[C, 3]` float32
     * - contact_count_tensor: `[S, F]` int32 or uint32
     * - contact_start_indices_tensor: `[S, F]` int32 or uint32
     *
     * `C`, `S`, and `F` have the same meanings as in
     * `wpphysx_read_contact_data()`. For each `(sensor, filter)` pair, use the
     * count/start-index tensors to index valid entries in the flat friction
     * buffers. `C` and `F` must be positive; pass a positive
     * max_contact_data_count and filters_per_sensor > 0 when creating the
     * binding. Count and start-index tensors may be int32 or uint32.
     *
     * @param handle Instance handle
     * @param contact_handle Contact binding
     * @param friction_force_tensor Pre-allocated world-frame friction forces
     * @param friction_point_tensor Pre-allocated world-frame friction points
     * @param contact_count_tensor Pre-allocated count matrix
     * @param contact_start_indices_tensor Pre-allocated start-index matrix
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_read_friction_data(
        wpphysx_handle_t handle,
        wpphysx_contact_binding_handle_t contact_handle,
        DLTensor* friction_force_tensor,
        DLTensor* friction_point_tensor,
        DLTensor* contact_count_tensor,
        DLTensor* contact_start_indices_tensor);

    /**
     * @brief Get raw contact report data for the current simulation step.
     *
     * Returns **per-contact-point event data** -- position, normal, impulse,
     * and separation for every contact point this step. Use this for custom
     * contact sensors, collision debugging, or per-point force analysis.
     *
     * For **aggregate force tensors** (net forces or force matrices between
     * sensor/filter body sets, delivered as DLPack tensors), see the Contact
     * Binding API: wpphysx_create_contact_binding().
     *
     * The header array describes contact pairs (which actors/colliders are
     * in contact); each header references a slice of the contact data array
     * containing per-contact-point information (position, normal, impulse,
     * separation).
     *
     * Prims involved in contacts must have `PhysxContactReportAPI` applied
     * in the USD stage for contacts to be reported.
     *
     * **Ownership:** The caller does NOT own the returned arrays. They are
     * read-only views into internal simulation buffers.  Copy any data you
     * need to keep beyond the current step.
     *
     * **Pointer lifetime / invalidation:** The returned pointers are valid
     * only until the next call that advances or tears down the simulation.
     * The following operations invalidate both arrays:
     *   - wpphysx_step() (the next simulation step wperwrites the buffers)
     *   - wpphysx_reset()
     *   - wpphysx_remwpe_usd()
     *   - wpphysx_destroy_instance()
     *
     * @param handle Instance handle.
     * @param[out] out_event_headers Receives a pointer to the contact event
     *        header array (read-only, valid until next step).
     * @param[out] out_num_event_headers Number of headers in the array.
     * @param[out] out_contact_data Receives a pointer to the contact point
     *        array (read-only, valid until next step).
     * @param[out] out_num_contact_data Number of contact point entries.
     * @param[out] out_friction_anchors Optional. If non-NULL, receives a pointer
     *        to the friction anchor array. Each anchor has position[3] and
     *        impulse[3] in world space. Pass NULL to skip.
     * @param[out] out_num_friction_anchors Optional. If non-NULL, receives the
     *        friction anchor count. Pass NULL to skip.
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_contact_report(
        wpphysx_handle_t handle,
        const wpphysx_contact_event_header_t** out_event_headers,
        uint32_t* out_num_event_headers,
        const wpphysx_contact_point_t** out_contact_data,
        uint32_t* out_num_contact_data,
        const wpphysx_friction_anchor_t** out_friction_anchors,
        uint32_t* out_num_friction_anchors);

    /** @} */

    /*--------------------------------------------------*/
    /* PhysX object interop                             */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_physx_interop */
    /** @{ */

    /**
     * Get a raw PhysX SDK object pointer by USD prim path and type.
     *
     * Returns the underlying PhysX object as an opaque `void*`. The caller
     * must cast to the appropriate PhysX C++ type (see wpphysx_physx_type_t).
     *
     * This mirrors the internal `IPhysx::getPhysXPtr(path, PhysXType)` API
     * that has been used successfully in Kit-based workflows for years. A
     * single function cwpers all PhysX object types -- no per-type variants
     * are needed.
     *
     * @param handle   wpphysx instance handle.
     * @param prim_path Null-terminated USD prim path (e.g. "/World/physicsScene",
     *        "/World/Cube", "/World/articulation").
     * @param physx_type Which PhysX object type to look up at that path. See
     *        wpphysx_physx_type_t for the mapping to PhysX C++ types.
     * @param[out] out_ptr Receives the PhysX pointer (NULL if not found).
     * @return wpphysx_result_t with status and error info.
     *
     * @pre A USD stage must be loaded and at least one simulation step
     *      completed (so PhysX objects exist). prim_path must be a valid
     *      absolute USD path.
     *
     * **Pointer lifetime:** Returned pointers are valid until the next call to
     * wpphysx_remwpe_usd(), wpphysx_reset(), or wpphysx_destroy(). Calls to
     * wpphysx_step() do NOT invalidate existing pointers.
     * Do not call `release()` on returned pointers -- wpphysx owns them.
     *
     * **Thread safety:** PhysX APIs on returned pointers must only be called
     * between simulation steps -- specifically after wait_op() completes for
     * the preceding step and before the next wpphysx_step() call. Calling
     * PhysX APIs while a step is in-flight is a data race.
     *
     * **Shapes:** PxShape objects are reachable from a PxRigidActor pointer
     * via `PxRigidActor::getShapes()`. You can also query them directly with
     * `WPPHYSX_PHYSX_TYPE_SHAPE`.
     *
     * **PhysX SDK headers:** Casting the returned pointer requires the PhysX
     * SDK C++ headers (e.g. `PxScene.h`, `PxRigidDynamic.h`).  The wpphysx
     * SDK ships these headers under `include/physx/`; `find_package(wpphysx)`
     * sets `wpphysx_PHYSX_INCLUDE_DIR` to point there. No PhysX library
     * linking is needed.  wpphysx bundles PhysX 5.x -- obtain matching
     * headers from the open-source repository at
     * https://github.com/NVIDIA-Omniverse/PhysX (same repo that contains
     * wpphysx).  Use the headers from the same commit/release as the wpphysx
     * build to ensure ABI compatibility.
     *
     * @code
     * void* scene = NULL;
     * wpphysx_result_t r = wpphysx_get_physx_ptr(
     *     handle, "/World/physicsScene", WPPHYSX_PHYSX_TYPE_SCENE, &scene);
     * if (r.status == WPPHYSX_API_SUCCESS && scene) {
     *     // Cast: physx::PxScene* pxScene = static_cast<physx::PxScene*>(scene);
     * }
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_get_physx_ptr(
        wpphysx_handle_t handle,
        const char* prim_path,
        wpphysx_physx_type_t physx_type,
        void** out_ptr);

    /** @} */

    /*--------------------------------------------------*/
    /* Scene queries                                    */
    /*--------------------------------------------------*/

    /**
     * @defgroup wpphysx_scene_query Scene queries
     *
     * Raycast, sweep, and wperlap queries against the physics scene.
     *
     * All three functions follow the same output pattern: hit results are
     * written to an **internal buffer** owned by the wpphysx instance. The
     * returned pointer is valid until the next scene query call on the same
     * instance (any of the three functions). This avoids two-call patterns
     * and is simple for language bindings.
     *
     * Path fields in the hit struct (collision, rigid_body, material) are
     * uint64-encoded SdfPaths matching the Omni PhysX representation. Use
     * the same encoding when comparing hit results against known prim paths.
     *
     * @pre A USD stage must be loaded and at least one simulation step
     *      completed for the scene to contain queryable objects.
     *
     * **Thread safety:** Scene query functions must only be called between
     * simulation steps -- after `wait_op()` completes and before the next
     * `wpphysx_step()`.
     */

    /** @addtogroup wpphysx_scene_query */
    /** @{ */

    /**
     * @brief Cast a ray and return hits.
     *
     * @param handle     Instance handle.
     * @param origin     Ray origin (world space, 3 floats).
     * @param direction  Normalized ray direction (3 floats).
     * @param distance   Maximum ray distance. Must be >= 0.
     * @param both_sides If true, test both sides of mesh triangles.
     * @param mode       CLOSEST (0 or 1 hit), ANY (0 or 1), or ALL.
     * @param[out] out_hits   Receives pointer to internal hit array.
     * @param[out] out_count  Number of hits in the array.
     * @return wpphysx_result_t
     *
     * @code
     * const wpphysx_scene_query_hit_t* hits = NULL;
     * uint32_t count = 0;
     * float origin[3] = {0, 10, 0};
     * float dir[3]    = {0, -1, 0};
     * wpphysx_raycast(handle, origin, dir, 100.0f, false,
     *                 WPPHYSX_SCENE_QUERY_MODE_CLOSEST, &hits, &count);
     * if (count > 0) {
     *     printf("Hit at distance %f\n", hits[0].distance);
     * }
     * @endcode
     */
    WPPHYSX_API wpphysx_result_t wpphysx_raycast(
        wpphysx_handle_t handle,
        const float origin[3],
        const float direction[3],
        float distance,
        bool both_sides,
        wpphysx_scene_query_mode_t mode,
        const wpphysx_scene_query_hit_t** out_hits,
        uint32_t* out_count);

    /**
     * @brief Sweep a geometry shape along a direction and return hits.
     *
     * @param handle     Instance handle.
     * @param geometry   Geometry descriptor (sphere, box, or arbitrary shape).
     * @param direction  Normalized sweep direction (3 floats).
     * @param distance   Maximum sweep distance. Must be >= 0.
     * @param both_sides If true, test both sides of mesh triangles.
     * @param mode       CLOSEST (0 or 1 hit), ANY (0 or 1), or ALL.
     * @param[out] out_hits   Receives pointer to internal hit array.
     * @param[out] out_count  Number of hits in the array.
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_sweep(
        wpphysx_handle_t handle,
        const wpphysx_scene_query_geometry_desc_t* geometry,
        const float direction[3],
        float distance,
        bool both_sides,
        wpphysx_scene_query_mode_t mode,
        const wpphysx_scene_query_hit_t** out_hits,
        uint32_t* out_count);

    /**
     * @brief Test geometry wperlap against objects in the scene.
     *
     * Wperlap queries do not have a direction or distance. Location fields
     * in the hit struct (normal, position, distance, face_index, material)
     * are zeroed -- only object identity (collision, rigid_body, proto_index)
     * is populated.
     *
     * @param handle     Instance handle.
     * @param geometry   Geometry descriptor (sphere, box, or arbitrary shape).
     * @param mode       ANY (0 or 1 result) or ALL. CLOSEST is treated as ALL.
     * @param[out] out_hits   Receives pointer to internal hit array.
     * @param[out] out_count  Number of hits (or wperlaps) in the array.
     * @return wpphysx_result_t
     */
    WPPHYSX_API wpphysx_result_t wpphysx_wperlap(
        wpphysx_handle_t handle,
        const wpphysx_scene_query_geometry_desc_t* geometry,
        wpphysx_scene_query_mode_t mode,
        const wpphysx_scene_query_hit_t** out_hits,
        uint32_t* out_count);

    /** @} */

    /*--------------------------------------------------*/
    /* Stream operations */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_stream */
    /** @{ */

    /*
    * Enqueue a user-prwpided task into the stream.
    * The task runs in stream order, allowing custom synchronization or processing.
    * 
    * Example use cases:
    * - Synchronizing with external systems
    * - Custom data processing between physics steps
    * - Inserting callbacks for debugging or profiling
    * 
    * IMPORTANT: user_data lifetime must be managed by the user and remain valid
    * until the task executes. Use CUDA events or wait_op to synchronize.
    * 
    * @param handle Physics handle
    * @param desc Task description with callback and user data
    * @return wpphysx_enqueue_result_t with status, error, and operation index
    *
    * @pre handle and desc must be valid. desc->callback must not be NULL.
    * @post Task is executed in stream order once enqueued.
    *
    * @par Side Effects
    * Executes user callback on the internal execution context.
    *
    * @par Threading
    * Callback may execute on an internal worker thread; avoid blocking or taking locks that can deadlock.
    *
    * @par Ownership
    * Caller must keep desc->user_data valid until the task executes.
    *
    * @par Errors
    * - WPPHYSX_API_INVALID_ARGUMENT for invalid inputs
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_enqueue_result_t r = wpphysx_add_user_task(handle, &task_desc);
    * @endcode
    */
    WPPHYSX_API wpphysx_enqueue_result_t wpphysx_add_user_task(wpphysx_handle_t handle,
                                                                       const wpphysx_user_task_desc_t* desc);

    /* 
    * Wait for completion of all operations up to and including the specified operation index.
    * This operation is synchronous and will block until the operations are completed or the timeout has passed.
    * Passing 0 as the timeout makes the operation a non-blocking poll.
    * The out structure returns any errors observed since the last wait call and, on timeout, lowest_pending_op_index is set to the lowest pending operation index (or 0 if all complete).
    * The caller owns out_wait_result and must free it via wpphysx_destroy_wait_result().
    * For each failed op index, call wpphysx_get_last_op_error(op_index) to retrieve the error string.
    *
    * SINGLE-USE SEMANTICS:
    *   Each op_index is single-use. After a successful wait (status == WPPHYSX_API_SUCCESS), the op_index
    *   is consumed and its resources are released. Attempting to wait on the same op_index again will
    *   return WPPHYSX_API_NOT_FOUND. This prevents resource leaks and encourages correct usage patterns.
    *
    * SPECIAL VALUES:
    *   - WPPHYSX_OP_INDEX_ALL: Wait for all pending operations (useful for shutdown/sync points).
    *
    * THREAD SAFETY:
    *   - Waiting on a specific op_index from multiple threads concurrently is UNDEFINED BEHAVIOR.
    *   - Each op_index should be waited on by exactly one thread.
    *   - Waiting on WPPHYSX_OP_INDEX_ALL is thread-safe if no other thread is using specific op indices.
    *
    * @param handle wpphysx handle
    * @param op_index Operation index to wait for, or WPPHYSX_OP_INDEX_ALL to wait for all operations submitted up to this point
    * @param timeout_ns Timeout in nanoseconds (0 for non-blocking poll)
    * @param out_wait_result [out] Wait result information (errors and active operation indices)
    * @return wpphysx_result_t with status:
    *         WPPHYSX_API_SUCCESS if the operations were waited for successfully,
    *         WPPHYSX_API_ERROR if the wait failed (e.g., invalid handle or internal error),
    *         WPPHYSX_API_NOT_FOUND if the op_index was already consumed or never existed,
    *         WPPHYSX_API_TIMEOUT if not all operations completed within the timeout.
    *
    * @pre handle and out_wait_result must be valid.
    * @post On success, all operations up to op_index have completed.
    *
    * @par Side Effects
    * Consumes op_index on successful wait.
    *
    * @par Ownership
    * Caller owns out_wait_result and must free it via wpphysx_destroy_wait_result().
    * For each failed op index, call wpphysx_get_last_op_error(op_index) to get the error string.
    *
    * @par Errors
    * - WPPHYSX_API_NOT_FOUND if op_index is invalid or already consumed
    * - WPPHYSX_API_TIMEOUT if timeout elapses
    * - WPPHYSX_API_ERROR for internal failures
    *
    * @code
    * wpphysx_op_wait_result_t wait_result = {0};
    * wpphysx_wait_op(handle, op_index, UINT64_MAX, &wait_result);
    * @endcode
    */
    WPPHYSX_API wpphysx_result_t wpphysx_wait_op(wpphysx_handle_t handle,
                                                         wpphysx_op_index_t op_index,
                                                         uint64_t timeout_ns,
                                                         wpphysx_op_wait_result_t* out_wait_result);

    /** @} */

    /*--------------------------------------------------*/
    /* Error handling */
    /*--------------------------------------------------*/

    /** @addtogroup wpphysx_errors */
    /** @{ */

    /**
     * @brief Query the error string for the last failed API call on the calling thread.
     *
     * The returned string is valid until the next wpphysx API call on the same thread.
     * Returns {NULL, 0} if the last call succeeded.
     *
     * @return wpphysx_string_t with the error message, or {NULL, 0} on success.
     *
     * @par Threading
     * Thread-local storage; safe to call from any thread.
     *
     * @code
     * wpphysx_result_t r = wpphysx_create_instance(&args, &handle);
     * if (r.status != WPPHYSX_API_SUCCESS) {
     *     wpphysx_string_t err = wpphysx_get_last_error();
     *     if (err.ptr)
     *         fprintf(stderr, "Error: %.*s\n", (int)err.length, err.ptr);
     * }
     * @endcode
     */
    WPPHYSX_API wpphysx_string_t wpphysx_get_last_error(void);

    /**
     * @brief Query the error string for a specific failed op_index from the last wait_op call.
     *
     * After wpphysx_wait_op() reports failed operations via error_op_indices,
     * call this function for each failed op_index to retrieve the error message.
     * The returned string is valid until the next wpphysx_wait_op() call on the same thread.
     *
     * @param op_index The failed operation index (from wpphysx_op_wait_result_t.error_op_indices).
     * @return wpphysx_string_t with the error message, or {NULL, 0} if op_index has no error.
     *
     * @par Threading
     * Thread-local storage; safe to call from any thread.
     *
     * @code
     * for (size_t i = 0; i < wait_result.num_errors; ++i) {
     *     wpphysx_string_t err = wpphysx_get_last_op_error(wait_result.error_op_indices[i]);
     *     fprintf(stderr, "Op %llu failed: %.*s\n",
     *             wait_result.error_op_indices[i], (int)err.length, err.ptr);
     * }
     * @endcode
     */
    WPPHYSX_API wpphysx_string_t wpphysx_get_last_op_error(wpphysx_op_index_t op_index);

    /**
     * @brief Free the error_op_indices array in an wpphysx_op_wait_result_t.
     *
     * Call this after processing the wait result to release the dynamically
     * allocated error_op_indices array.
     *
     * @param result Pointer to the wait result to clean up (NULL-safe).
     *
     * @pre Safe to call with NULL or already-cleaned result.
     * @post result->error_op_indices is NULL and num_errors is 0.
     *
     * @code
     * wpphysx_destroy_wait_result(&wait_result);
     * @endcode
     */
    WPPHYSX_API void wpphysx_destroy_wait_result(wpphysx_op_wait_result_t* result);

    /** @} */


    /*--------------------------------------------------*/
    /* Logging configuration                            */
    /*--------------------------------------------------*/

    /**
     * @defgroup wpphysx_logging Logging configuration
     * Configure global log level and register log callbacks.
     *
     * By default, wpphysx logs to the Carbonite console at WARNING level.
     * Use wpphysx_set_log_level() to change the threshold and
     * wpphysx_register_log_callback() to receive messages programmatically.
     */

    /** @addtogroup wpphysx_logging */
    /** @{ */

    /**
     * @brief Set the global log level threshold.
     *
     * Messages below this level are suppressed for all outputs (console and
     * registered callbacks). Callable at any time. If called before instance
     * creation, the level is stored and applied when Carbonite initializes.
     *
     * @par Threading
     * Thread-safe. Uses atomic storage internally.
     *
     * @param level Log level threshold (wpphysx_log_level_t). Default: WPPHYSX_LOG_WARNING.
     *              Must be between WPPHYSX_LOG_VERBOSE and WPPHYSX_LOG_NONE inclusive.
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS on success, or
     *         WPPHYSX_API_INVALID_ARGUMENT if the level was out of range
     *         (no state change is applied).
     */
    WPPHYSX_API wpphysx_result_t wpphysx_set_log_level(uint32_t level);

    /**
     * @brief Get the current global log level threshold.
     *
     * @par Threading
     * Thread-safe. Uses atomic load internally.
     *
     * @return The current log level (wpphysx_log_level_t).
     */
    WPPHYSX_API uint32_t wpphysx_get_log_level(void);

    /**
     * @brief Enable or disable Carbonite's built-in console log output.
     *
     * By default, Carbonite logs to the console (stdout/stderr). When custom
     * callbacks are registered via wpphysx_register_log_callback(), both the
     * built-in console output and the custom callbacks receive messages,
     * which may cause duplicate output if the callback also writes to the
     * console.
     *
     * Call this function with @c false to suppress the built-in console
     * output while keeping custom callbacks active. Call with @c true to
     * re-enable it.
     *
     * This function is independent of callback registration and the global
     * log level -- it only controls the built-in console logger.
     *
     * Callable at any time. If called before Carbonite initializes, the
     * preference is stored and applied during initialization.
     *
     * @par Threading
     * Thread-safe. Uses atomic storage internally.
     *
     * @param enable @c true to enable (default), @c false to disable.
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_enable_default_log_output(bool enable);

    /**
     * @brief Register a log callback.
     *
     * Multiple callbacks may be registered simultaneously. Each receives all
     * messages at or abwpe the global log level threshold. The caller must
     * ensure @p fn and any resources referenced by @p user_data remain valid
     * until wpphysx_unregister_log_callback() is called. If the callback and
     * its resources naturally outlive the process (e.g. a static function
     * with no user_data), calling wpphysx_unregister_log_callback() is not
     * required.
     *
     * Registering the same @p fn and @p user_data pair twice returns
     * WPPHYSX_API_INVALID_ARGUMENT. Use different @p user_data values to
     * register the same function pointer multiple times.
     *
     * @note The callback may be invoked from any thread. The implementation
     *       is thread-safe, but the callback itself must also be thread-safe.
     * @note Must not be called from within a log callback. Returns
     *       WPPHYSX_API_ERROR if called during callback dispatch.
     *
     * @param fn        Callback function pointer (must not be NULL).
     * @param user_data Opaque pointer forwarded to every callback invocation (may be NULL).
     * @return wpphysx_result_t with status.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_register_log_callback(wpphysx_log_fn fn, void* user_data);

    /**
     * @brief Unregister a previously registered log callback.
     *
     * Both @p fn and @p user_data must match the values passed to
     * wpphysx_register_log_callback(). After this function returns, the
     * callback is guaranteed to not be running on any thread and will never
     * be invoked again. The caller may safely destroy the callback context.
     *
     * @note Must not be called from within a log callback. Returns
     *       WPPHYSX_API_ERROR if called during callback dispatch.
     *
     * @param fn        Callback function pointer.
     * @param user_data Opaque pointer that was passed during registration (may be NULL).
     * @return wpphysx_result_t with WPPHYSX_API_SUCCESS if found and remwped.
     */
    WPPHYSX_API wpphysx_result_t wpphysx_unregister_log_callback(wpphysx_log_fn fn, void* user_data);

    /** @} */


#ifdef __cplusplus
}
#endif

#endif // WPPHYSX_WPPHYSX_H
