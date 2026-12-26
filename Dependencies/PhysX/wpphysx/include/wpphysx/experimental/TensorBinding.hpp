// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

#ifndef WPPHYSX_EXPERIMENTAL_TENSOR_BINDING_HPP
#define WPPHYSX_EXPERIMENTAL_TENSOR_BINDING_HPP

//
// C++17 RAII wrapper for wpphysx_tensor_binding_handle_t
// Prwpides automatic cleanup and thin C++ wrappers for tensor binding C API functions
//

#include "wpphysx/wpphysx.h"
#include "wpphysx/wpphysx_export.h"

namespace wpphysx {

/**
 * @brief RAII wrapper for wpphysx_tensor_binding_handle_t
 *
 * Automatically calls wpphysx_destroy_tensor_binding on destruction.
 * Mwpe-only (non-copyable) to ensure unique ownership.
 *
 * Created via PhysX::createTensorBinding(). Do not construct directly.
 *
 * Example:
 *   TensorBinding binding;
 *   physx.createTensorBinding(binding, "/World/robot", WPPHYSX_TENSOR_ARTICULATION_DOF_POSITION_F32);
 *   binding.read(myTensor);
 */
class WPPHYSX_API TensorBinding {
public:
    TensorBinding();
    ~TensorBinding();

    TensorBinding(TensorBinding&& other) noexcept;
    TensorBinding& operator=(TensorBinding&& other) noexcept;

    TensorBinding(const TensorBinding&) = delete;
    TensorBinding& operator=(const TensorBinding&) = delete;

    /// Get the raw binding handle (for use with C API)
    wpphysx_tensor_binding_handle_t handle() const { return m_bindingHandle; }

    /// Check if this binding is valid
    explicit operator bool() const { return m_bindingHandle != 0; }

    /// Query the tensor spec (dtype, ndim, shape)
    wpphysx_api_status_t spec(wpphysx_tensor_spec_t& out_spec) const;

    /// Query articulation topology metadata (dof_count, body_count, joint_count,
    /// fixed_tendon_count, spatial_tendon_count, is_fixed_base).
    /// Only valid for articulation bindings; returns WPPHYSX_API_ERROR otherwise.
    wpphysx_api_status_t metadata(wpphysx_articulation_metadata_t& out_metadata) const;

    /// Read simulation data into a DLTensor
    wpphysx_api_status_t read(DLTensor& dst) const;

    /// Write data from a DLTensor, optionally with an index tensor for sparse updates
    wpphysx_api_status_t write(const DLTensor& src, const DLTensor* indices = nullptr) const;

    /// Write data from a DLTensor using a boolean mask for selective updates
    wpphysx_api_status_t writeMasked(const DLTensor& src, const DLTensor& mask) const;

    /// Explicitly destroy the binding (called automatically by destructor)
    void destroy();

private:
    friend class PhysX;
    TensorBinding(wpphysx_handle_t instanceHandle, wpphysx_tensor_binding_handle_t bindingHandle);

    wpphysx_handle_t m_instanceHandle;
    wpphysx_tensor_binding_handle_t m_bindingHandle;
};

} // namespace wpphysx

#endif // WPPHYSX_EXPERIMENTAL_TENSOR_BINDING_HPP
