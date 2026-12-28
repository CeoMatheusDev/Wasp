/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>
#include <ranges>

#include <cstring>

#include <tracy/Tracy.hpp>

#include <WpMaths/FMatrix3.h>
#include <WpMaths/FMatrix4.h>
#include <WpMaths/FVector2.h>
#include <WpMaths/FVector3.h>
#include <WpMaths/FVector4.h>

#include <WpRendering/Context/Driver.h>
#include <WpRendering/Data/UniformInfo.h>
#include <WpRendering/Utils/Conversions.h>

#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>

#include <WpRendering/Data/Material.h>
#include <WpRendering/Resources/Texture.h>

#include <WpTools/Utils/OptRef.h>

namespace
{
	template<typename T>
	inline void HashCombine(std::size_t& seed, const T& value)
	{
		// A large odd constant derived from the golden ratio (64-bit variant).
		// It helps distribute bits more uniformly and reduce clustering/collisions.
		constexpr std::size_t kHashCombineConstant = 0x9e3779b97f4a7c15ULL;

		seed ^= std::hash<T>{}(value)
			+ kHashCombineConstant 
			// Bit mixing. They spread entropy from earlier values so order matters
			// and nearby hashes don't collapse into similar outputs.
			+ (seed << 6)
			+ (seed >> 2);
	}

	WpRendering::Data::MaterialPropertyType UniformToPropertyValue(const std::any& p_uniformValue)
	{
		ZoneScoped;

		using namespace WpMaths;

		auto as = [&]<typename T>() -> std::optional<T> {
			return
				p_uniformValue.type() == typeid(T) ?
				std::optional<T>{std::any_cast<T>(p_uniformValue)} :
				std::nullopt;
		};

		if (auto value = as.operator()<bool>()) return *value;
		if (auto value = as.operator()<int>()) return *value;
		if (auto value = as.operator()<float>()) return *value;
		if (auto value = as.operator()<FVector2>()) return *value;
		if (auto value = as.operator()<FVector3>()) return *value;
		if (auto value = as.operator()<FVector4>()) return *value;
		if (auto value = as.operator()<FMatrix3>()) return *value;
		if (auto value = as.operator()<FMatrix4>()) return *value;
		if (auto value = as.operator()<WpRendering::Graphics::Texture*>())
		{
			// If the graphics texture has a value use it as is
			if (*value) return *value;

			// If it's nullptr, default to an empty WpRendering::Resources::Texture*
			return static_cast<WpRendering::Resources::Texture*>(nullptr);
		}
		if (auto value = as.operator()<WpRendering::Resources::Texture*>()) return *value;

		return std::monostate{};
	}

	uint32_t UniformTypeSize(WpRendering::Types::EUniformType p_type)
	{
		using enum WpRendering::Types::EUniformType;
		switch (p_type)
		{
		case BOOL:
		case INT:
		case UNSIGNED_INT:
		case FLOAT:		return 4;
		case FLOAT_VEC2:	return 8;
		case FLOAT_VEC3:	return 12;
		case FLOAT_VEC4:	return 16;
		case FLOAT_MAT3:	return 48;
		case FLOAT_MAT4:	return 64;
		default:			return 0;
		}
	}

	template<typename T>
	std::optional<T> TryGetPropertyValue(const WpRendering::Data::MaterialPropertyType& p_value)
	{
		if (const auto* value = std::get_if<T>(&p_value))
			return *value;
		return std::nullopt;
	}

}

WpRendering::Data::Material::Material(WpRendering::Resources::Shader* p_shader)
{
	SetShader(p_shader);
}

void WpRendering::Data::Material::SetShader(WpRendering::Resources::Shader* p_shader)
{
	m_shader = p_shader;

	if (m_shader)
	{
		m_properties.clear();
		UpdateProperties();
	}
	else
	{
		m_properties.clear();
		InvalidatePropertySignature();
	}
}

WpTools::Utils::OptRef<WpRendering::Graphics::ShaderProgram> WpRendering::Data::Material::GetVariant(
	std::optional<const std::string_view> p_pass,
	WpTools::Utils::OptRef<const Data::FeatureSet> p_override
) const
{
	if (m_shader)
	{
		return m_shader->GetVariant(
			p_pass,
			p_override.value_or(m_features)
		);
	}
	
	return std::nullopt;
}

void WpRendering::Data::Material::UpdateProperties()
{
	InvalidatePropertySignature();

	// Collect all uniform names currently used by the shader
	std::unordered_set<std::string> usedUniforms;

	auto variants_view = m_shader->GetVariants()
		| std::views::values
		| std::views::join
		| std::views::values;

	for (const auto& variant : variants_view)
	{
		for (const auto& uniformInfo : variant->GetUniforms())
		{
			const auto& name = uniformInfo.name;
			usedUniforms.insert(name);

			if (!m_properties.contains(name))
			{
				const auto defaultValue = UniformToPropertyValue(uniformInfo.value);
				m_properties.emplace(name, MaterialProperty{
					.value = defaultValue,
					.defaultValue = defaultValue,
					.singleUse = false
				});
			}
		}
	}

	std::erase_if(m_properties, [&usedUniforms](const auto& property) {
		return !usedUniforms.contains(property.first);
	});
}

WpRendering::Data::MaterialSignatureSet WpRendering::Data::Material::Bind(
	std::optional<const std::string_view> p_pass,
	WpTools::Utils::OptRef<const Data::FeatureSet> p_featureSetOverride,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube,
	std::optional<MaterialSignatureSet> p_previousMaterialSignature
)
{
	ZoneScoped;

	WPASSERT(IsValid(), "Attempting to bind an invalid material.");

	auto& program = m_shader->GetVariant(
		p_pass,
		p_featureSetOverride.value_or(m_features)
	);

	const auto signature = CalculateSignature(
		program,
		p_emptyTexture2D,
		p_emptyTextureCube
	);

	// Ensure the Vulkan descriptor state for this program and activate it
	// on the driver (used by the next Driver::Draw call).
	auto& programState = EnsureProgramState(program, p_emptyTexture2D, p_emptyTextureCube);

	if (auto* driver = Context::Driver::GetInstance())
	{
		const uint32_t slot = driver->GetCurrentFrameIndex();
		driver->SetActiveProgram(&program, programState.descriptorSets[slot]);
	}

	m_programInUse = program;

	(void)p_previousMaterialSignature;
	return signature;
}

WpRendering::Graphics::Texture* WpRendering::Data::Material::ResolvePropertyTexture(const MaterialPropertyType& p_value) const
{
	if (const auto* textureHandle = std::get_if<Graphics::Texture*>(&p_value))
		return *textureHandle;

	if (const auto* texture = std::get_if<WpRendering::Resources::Texture*>(&p_value))
	{
		if (*texture != nullptr)
			return &(*texture)->GetTexture();
	}

	return nullptr;
}

WpRendering::Data::Material::MaterialProgramState& WpRendering::Data::Material::EnsureProgramState(
	Graphics::ShaderProgram& p_program,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube
)
{
	auto it = m_programStates.find(&p_program);
	if (it == m_programStates.end())
		it = m_programStates.emplace(&p_program, std::make_unique<MaterialProgramState>()).first;

	auto& state = *it->second;

	auto* driver = Context::Driver::GetInstance();
	WPASSERT(driver != nullptr, "Material used without a driver");

	const uint32_t slot = driver->GetCurrentFrameIndex();

	if (!state.initialized)
	{
		state.uniformsByName.clear();

		uint32_t uboSize = 16;
		for (const auto& uniform : p_program.GetUniforms())
		{
			state.uniformsByName.emplace(uniform.name, &uniform);
			if (!uniform.IsSampler())
				uboSize = std::max(uboSize, uniform.offset + UniformTypeSize(uniform.type));
		}
		// std140 blocks are 16-byte aligned
		state.uboSize = (uboSize + 15) / 16 * 16;

		for (uint32_t i = 0; i < 2; ++i)
		{
			/* Per-frame slot buffer, written on every Bind: host-visible, and only
			 * usable as a uniform buffer (the material set writes it as UBO) */
			state.uniformBuffers[i].Allocate(
				state.uboSize,
				Types::EAccessSpecifier::DYNAMIC_DRAW,
				Types::EBufferMemory::HOST_VISIBLE,
				VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
			);

			if (p_program.GetMaterialSetLayout() != VK_NULL_HANDLE)
			{
				VkDescriptorSetLayout layout = p_program.GetMaterialSetLayout();
				VkDescriptorSetAllocateInfo allocInfo{};
				allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
				allocInfo.descriptorPool = driver->GetDescriptorPool();
				allocInfo.descriptorSetCount = 1;
				allocInfo.pSetLayouts = &layout;

				if (vkAllocateDescriptorSets(driver->GetVkDevice(), &allocInfo, &state.descriptorSets[i]) != VK_SUCCESS)
				{
					WPLOG_WARNING("Failed to allocate material descriptor set");
					state.descriptorSets[i] = VK_NULL_HANDLE;
				}
			}
			state.descriptorDirty[i] = true;
			state.boundTextures[i].clear();
		}

		state.initialized = true;
	}

	// Refresh the current slot's descriptor set if the bound textures changed
	std::vector<Graphics::Texture*> currentTextures;
	std::vector<VkWriteDescriptorSet> writes;
	std::vector<VkDescriptorImageInfo> imageInfos;
	std::vector<VkDescriptorBufferInfo> bufferInfos;

	const bool hasMaterialUBO = p_program.GetMaterialBindingCount() > 0 &&
		p_program.GetMaterialBindings()[0].binding == 0 &&
		p_program.GetMaterialBindings()[0].descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

	if (hasMaterialUBO)
	{
		VkDescriptorBufferInfo bufferInfo{};
		bufferInfo.buffer = state.uniformBuffers[slot].GetVkBuffer();
		bufferInfo.offset = 0;
		bufferInfo.range = state.uboSize;
		bufferInfos.push_back(bufferInfo);

		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = state.descriptorSets[slot];
		write.dstBinding = 0;
		write.dstArrayElement = 0;
		write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		write.descriptorCount = 1;
		write.pBufferInfo = &bufferInfos.back();
		writes.push_back(write);
	}

	for (const auto& uniform : p_program.GetUniforms())
	{
		if (!uniform.IsSampler())
			continue;

		Graphics::Texture* texture = nullptr;
		if (auto property = GetProperty(uniform.name))
			texture = ResolvePropertyTexture(property.value().value);

		if (!texture)
			texture = uniform.type == Types::EUniformType::SAMPLER_CUBE ? p_emptyTextureCube : p_emptyTexture2D;

		currentTextures.push_back(texture);

		if (!texture || !texture->IsValid() || texture->GetVkImageView() == VK_NULL_HANDLE)
			continue;

		// Sampling requires SHADER_READ_ONLY_OPTIMAL
		if (texture->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
		{
			if (VkCommandBuffer cmd = driver->GetCommandBuffer())
			{
				texture->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					WpRendering::Utils::GetFormatAspectMask(texture->GetVkFormat()));
			}
		}

		VkDescriptorImageInfo imageInfo{};
		imageInfo.sampler = texture->GetVkSampler();
		imageInfo.imageView = texture->GetVkImageView();
		imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos.push_back(imageInfo);

		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = state.descriptorSets[slot];
		write.dstBinding = uniform.binding;
		write.dstArrayElement = 0;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.descriptorCount = 1;
		write.pImageInfo = &imageInfos.back();
		writes.push_back(write);
	}

	const bool texturesChanged = currentTextures != state.boundTextures[slot];
	if ((state.descriptorDirty[slot] || texturesChanged) && !writes.empty() &&
		state.descriptorSets[slot] != VK_NULL_HANDLE)
	{
		// Writes reference imageInfos/bufferInfos by pointer into vectors that may
		// reallocate during push_back; rebuild pImageInfo/pBufferInfo pointers first.
		size_t bufferInfoIndex = 0;
		size_t imageInfoIndex = 0;
		for (auto& write : writes)
		{
			if (write.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
				write.pBufferInfo = &bufferInfos[bufferInfoIndex++];
			else if (write.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
				write.pImageInfo = &imageInfos[imageInfoIndex++];
		}
		vkUpdateDescriptorSets(driver->GetVkDevice(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
		state.descriptorDirty[slot] = false;
		state.boundTextures[slot] = currentTextures;
	}

	return state;
}

void WpRendering::Data::Material::UploadProperties(
	bool uploadStableProperties,
	bool uploadSingleUseProperties,
	Graphics::Texture* /*p_emptyTexture2D*/,
	Graphics::Texture* /*p_emptyTextureCube*/
)
{
	ZoneScoped;

	WPASSERT(m_programInUse.has_value(), "Cannot upload properties before binding");

	using namespace WpMaths;
	using namespace Types;

	auto& program = m_programInUse.value();

	auto stateIt = m_programStates.find(&program);
	if (stateIt == m_programStates.end())
		return;
	auto& state = *stateIt->second;

	auto* driver = Context::Driver::GetInstance();
	WPASSERT(driver != nullptr, "Material used without a driver");
	const uint32_t slot = driver->GetCurrentFrameIndex();

	// CPU staging buffer for the whole material UBO, seeded from the shadow
	// copy so properties not touched by this upload keep their previous values.
	if (state.shadowData.size() != state.uboSize)
		state.shadowData.assign(state.uboSize, 0);
	std::vector<uint8_t> uboData = state.shadowData;

	auto writeBytes = [&](uint32_t p_offset, const void* p_data, uint32_t p_size) {
		if (p_offset + p_size <= uboData.size() && p_data)
			std::memcpy(uboData.data() + p_offset, p_data, p_size);
	};

	for (auto& [name, prop] : m_properties)
	{
		if (!uploadStableProperties && !prop.singleUse) continue;
		if (!uploadSingleUseProperties && prop.singleUse) continue;

		const auto uniformIt = state.uniformsByName.find(name);
		if (uniformIt == state.uniformsByName.end())
			continue; // Skip: current program isn't using this uniform

		const auto& uniformInfo = *uniformIt->second;
		auto& value = prop.value;
		const uint32_t offset = uniformInfo.offset;

		switch (uniformInfo.type)
		{
		case EUniformType::BOOL:
			if (auto v = TryGetPropertyValue<bool>(value))
			{
				const uint32_t bits = *v ? 1u : 0u;
				writeBytes(offset, &bits, 4);
			}
			break;
		case EUniformType::INT:
		case EUniformType::UNSIGNED_INT:
			if (auto v = TryGetPropertyValue<int>(value))
			{
				const int32_t bits = *v;
				writeBytes(offset, &bits, 4);
			}
			break;
		case EUniformType::FLOAT:
			if (auto v = TryGetPropertyValue<float>(value))
				writeBytes(offset, &*v, 4);
			break;
		case EUniformType::FLOAT_VEC2:
			if (auto v = TryGetPropertyValue<FVector2>(value))
				writeBytes(offset, &v->x, 8);
			break;
		case EUniformType::FLOAT_VEC3:
			if (auto v = TryGetPropertyValue<FVector3>(value))
				writeBytes(offset, &v->x, 12);
			break;
		case EUniformType::FLOAT_VEC4:
			if (auto v = TryGetPropertyValue<FVector4>(value))
				writeBytes(offset, &v->x, 16);
			break;
		case EUniformType::FLOAT_MAT3:
			if (auto v = TryGetPropertyValue<FMatrix3>(value))
			{
				auto t = FMatrix3::Transpose(*v);
				// Column-major into std140 columns (stride 16)
				for (uint32_t col = 0; col < 3; ++col)
				{
					const float column[3] = { t(0, col), t(1, col), t(2, col) };
					writeBytes(offset + col * 16, column, 12);
				}
			}
			break;
		case EUniformType::FLOAT_MAT4:
			if (auto v = TryGetPropertyValue<FMatrix4>(value))
			{
				auto t = FMatrix4::Transpose(*v);
				float elements[16];
				for (uint32_t col = 0; col < 4; ++col)
					for (uint32_t row = 0; row < 4; ++row)
						elements[col * 4 + row] = t(row, col);
				writeBytes(offset, elements, 64);
			}
			break;
		default:
			break; // Samplers are bound through descriptor sets (see EnsureProgramState)
		}

		if (prop.singleUse)
		{
			value = prop.defaultValue;
		}
	}

	state.shadowData = uboData;
	state.uniformBuffers[slot].Upload(uboData.data());
}

void WpRendering::Data::Material::Unbind(bool p_resetBoundProgram)
{
	ZoneScoped;

	WPASSERT(IsValid(), "Attempting to unbind an invalid material.");
	WPASSERT(m_programInUse.has_value(), "Attempting to unbind a material that hasn't been bound");

	// Vulkan: programs are not bound statefully; nothing to reset.
	(void)p_resetBoundProgram;

	m_programInUse.reset();
}

bool WpRendering::Data::Material::HasProperty(const std::string& p_name) const
{
	WPASSERT(IsValid(), "Attempting to call HasProperty on an invalid material.");
	return m_properties.contains(p_name);
}

void WpRendering::Data::Material::SetProperty(const std::string p_name, const MaterialPropertyType& p_value, bool p_singleUse)
{
	WPASSERT(IsValid(), "Attempting to SetProperty on an invalid material.");
	WPASSERT(HasProperty(p_name), "Attempting to SetProperty on a non-existing property.");

	m_properties[p_name].value = p_value;
	m_properties[p_name].singleUse = p_singleUse;

	if (p_singleUse)
	{
		++m_singleUsePropertySignatureVersion;
	}
	else
	{
		++m_stablePropertySignatureVersion;
	}
}

bool WpRendering::Data::Material::TrySetProperty(const std::string& p_name, const MaterialPropertyType& p_value, bool p_singleUse)
{
	if (HasProperty(p_name))
	{
		SetProperty(p_name, p_value, p_singleUse);
		return true;
	}

	return false;
}

WpTools::Utils::OptRef<const WpRendering::Data::MaterialProperty> WpRendering::Data::Material::GetProperty(const std::string p_key) const
{
	WPASSERT(IsValid(), "Attempting to GetProperty on an invalid material.");

	if (m_properties.find(p_key) != m_properties.end())
	{
		return m_properties.at(p_key);
	}

	return std::nullopt;
}

WpRendering::Resources::Shader*& WpRendering::Data::Material::GetShader()
{
	return m_shader;
}

bool WpRendering::Data::Material::HasShader() const
{
	return m_shader;
}

bool WpRendering::Data::Material::IsValid() const
{
	return HasShader();
}

void WpRendering::Data::Material::SetOrthographicSupport(bool p_supportOrthographic)
{
	m_supportOrthographic = p_supportOrthographic;
}

void WpRendering::Data::Material::SetPerspectiveSupport(bool p_supportPerspective)
{
	m_supportPerspective = p_supportPerspective;
}

void WpRendering::Data::Material::SetDrawOrder(int p_order)
{
	m_drawOrder = p_order;
}

void WpRendering::Data::Material::SetBlendable(bool p_transparent)
{
	m_blendable = p_transparent;
}

void WpRendering::Data::Material::SetUserInterface(bool p_userInterface)
{
	m_userInterface = p_userInterface;
}

void WpRendering::Data::Material::SetBackfaceCulling(bool p_backfaceCulling)
{
	m_backfaceCulling = p_backfaceCulling;
}

void WpRendering::Data::Material::SetFrontfaceCulling(bool p_frontfaceCulling)
{
	m_frontfaceCulling = p_frontfaceCulling;
}

void WpRendering::Data::Material::SetDepthTest(bool p_depthTest)
{
	m_depthTest = p_depthTest;
}

void WpRendering::Data::Material::SetDepthWriting(bool p_depthWriting)
{
	m_depthWriting = p_depthWriting;
}

void WpRendering::Data::Material::SetColorWriting(bool p_colorWriting)
{
	m_colorWriting = p_colorWriting;
}

void WpRendering::Data::Material::SetCastShadows(bool p_castShadows)
{
	m_castShadows = p_castShadows;
}

void WpRendering::Data::Material::SetReceiveShadows(bool p_receiveShadows)
{
	m_receiveShadows = p_receiveShadows;
}

void WpRendering::Data::Material::SetCapturedByReflectionProbes(bool p_capturedByReflectionProbes)
{
	m_capturedByReflectionProbes = p_capturedByReflectionProbes;
}

void WpRendering::Data::Material::SetReceiveReflections(bool p_receiveReflections)
{
	m_receiveReflections = p_receiveReflections;
}

void WpRendering::Data::Material::SetGPUInstances(int p_instances)
{
	m_gpuInstances = p_instances;
}

int WpRendering::Data::Material::GetDrawOrder() const
{
	return m_drawOrder;
}

bool WpRendering::Data::Material::IsBlendable() const
{
	return m_blendable;
}

bool WpRendering::Data::Material::IsUserInterface() const
{
	return m_userInterface;
}

bool WpRendering::Data::Material::HasBackfaceCulling() const
{
	return m_backfaceCulling;
}

bool WpRendering::Data::Material::HasFrontfaceCulling() const
{
	return m_frontfaceCulling;
}

bool WpRendering::Data::Material::HasDepthTest() const
{
	return m_depthTest;
}

bool WpRendering::Data::Material::HasDepthWriting() const
{
	return m_depthWriting;
}

bool WpRendering::Data::Material::HasColorWriting() const
{
	return m_colorWriting;
}

bool WpRendering::Data::Material::IsShadowCaster() const
{
	return m_castShadows;
}

bool WpRendering::Data::Material::IsShadowReceiver() const
{
	return m_receiveShadows;
}

bool WpRendering::Data::Material::IsCapturedByReflectionProbes() const
{
	return m_capturedByReflectionProbes;
}

bool WpRendering::Data::Material::IsReflectionReceiver() const
{
	return m_receiveReflections;
}

int WpRendering::Data::Material::GetGPUInstances() const
{
	return m_gpuInstances;
}

const WpRendering::Data::StateMask WpRendering::Data::Material::GenerateStateMask() const
{
	StateMask stateMask;
	stateMask.depthWriting = m_depthWriting;
	stateMask.colorWriting = m_colorWriting;
	stateMask.blendable = m_blendable;
	stateMask.depthTest = m_depthTest;
	stateMask.frontfaceCulling = m_frontfaceCulling;
	stateMask.backfaceCulling = m_backfaceCulling;
	return stateMask;
}

WpRendering::Data::Material::PropertyMap& WpRendering::Data::Material::GetProperties()
{
	return m_properties;
}

WpRendering::Data::FeatureSet& WpRendering::Data::Material::GetFeatures()
{
	return m_features;
}

void WpRendering::Data::Material::SetFeatures(const Data::FeatureSet& p_features)
{
	m_features = p_features;
}

void WpRendering::Data::Material::AddFeature(const std::string& p_feature)
{
	m_features.insert(p_feature);
}

void WpRendering::Data::Material::RemoveFeature(const std::string& p_feature)
{
	m_features.erase(p_feature);
}

bool WpRendering::Data::Material::HasFeature(const std::string& p_feature) const
{
	return m_features.contains(p_feature);
}

bool WpRendering::Data::Material::SupportsFeature(const std::string& p_feature) const
{
	return m_shader &&
		(m_shader->GetFeatures().contains(p_feature) ||
		 m_shader->GetEngineFeatures().contains(p_feature));
}

bool WpRendering::Data::Material::HasPass(const std::string& p_pass) const
{
	return m_shader->GetPasses().contains(p_pass);
}

bool WpRendering::Data::Material::SupportsOrthographic() const
{
	return m_supportOrthographic;
}

bool WpRendering::Data::Material::SupportsPerspective() const
{
	return m_supportPerspective;
}

bool WpRendering::Data::Material::SupportsProjectionMode(WpRendering::Settings::EProjectionMode p_projectionMode) const
{
	using enum WpRendering::Settings::EProjectionMode;

	switch (p_projectionMode)
	{
	case ORTHOGRAPHIC: return SupportsOrthographic();
	case PERSPECTIVE: return SupportsPerspective();
	}

	return true;
}

void WpRendering::Data::Material::InvalidatePropertySignature()
{
	++m_stablePropertySignatureVersion;
	++m_singleUsePropertySignatureVersion;
}

WpRendering::Data::MaterialSignatureSet WpRendering::Data::Material::CalculateSignature(
	Graphics::ShaderProgram& p_selectedProgram,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube
)
{
	ZoneScoped;

	MaterialSignatureSet signature;

	// Bind
	HashCombine(signature.bindSignature, this);
	HashCombine(signature.bindSignature, &p_selectedProgram);

	// Stable Properties
	signature.stablePropertySignature = signature.bindSignature;
	HashCombine(signature.stablePropertySignature, m_stablePropertySignatureVersion);
	HashCombine(signature.stablePropertySignature, p_emptyTexture2D);
	HashCombine(signature.stablePropertySignature, p_emptyTextureCube);

	// Single Use Properties
	signature.singleUsePropertySignature = signature.bindSignature;
	HashCombine(signature.singleUsePropertySignature, m_singleUsePropertySignatureVersion);
	HashCombine(signature.singleUsePropertySignature, p_emptyTexture2D);
	HashCombine(signature.singleUsePropertySignature, p_emptyTextureCube);

	return signature;
}
