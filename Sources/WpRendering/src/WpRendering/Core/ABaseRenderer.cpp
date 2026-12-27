/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <functional>

#include <WpRendering/Graphics/Texture.h>
#include <tracy/Tracy.hpp>

#include <WpRendering/Core/ABaseRenderer.h>
#include <WpRendering/Resources/Loaders/TextureLoader.h>

std::atomic_bool WpRendering::Core::ABaseRenderer::s_isDrawing{ false };

namespace
{
	const WpRendering::Entities::Camera kDefaultCamera;

	constexpr auto kUnitQuadVertices = std::to_array<WpRendering::Geometry::Vertex>({
		{ {-1.0f, -1.0f, 0.0f}, {0.0f, 0.0f} }, // Bottom-left
		{ { 1.0f, -1.0f, 0.0f}, {1.0f, 0.0f} }, // Bottom-right
		{ { 1.0f,  1.0f, 0.0f}, {1.0f, 1.0f} }, // Top-right
		{ {-1.0f,  1.0f, 0.0f}, {0.0f, 1.0f} }  // Top-left
	});

	constexpr auto kUnitQuadIndices = std::to_array<uint32_t>({
		0, 1, 2, // First triangle
		0, 2, 3  // Second triangle
	});

	constexpr auto kWhitePixel = std::to_array<uint8_t>({ 255, 255, 255, 255 });
	constexpr auto kBlackPixel = std::to_array<uint8_t, 6 * 4>({ 0 });
}

WpRendering::Core::ABaseRenderer::ABaseRenderer(Context::Driver& p_driver) : 
	m_driver(p_driver),
	m_isDrawing(false),
	m_emptyTexture2D{ Types::ETextureType::TEXTURE_2D },
	m_emptyTextureCube{ Types::ETextureType::TEXTURE_CUBE },
	m_unitQuad(kUnitQuadVertices, kUnitQuadIndices)
{
	const auto kEmptyTextureDesc = WpRendering::Data::TextureDesc{
		.width = 1,
		.height = 1,
		.minFilter = Types::ETextureFilteringMode::NEAREST,
		.magFilter = Types::ETextureFilteringMode::NEAREST,
		.horizontalWrap = Types::ETextureWrapMode::REPEAT,
		.verticalWrap = Types::ETextureWrapMode::REPEAT,
		.internalFormat = Types::EInternalFormat::RGBA8,
		.useMipMaps = false
	};

	m_emptyTexture2D.Allocate(kEmptyTextureDesc);
	m_emptyTexture2D.Upload(kWhitePixel.data(), Types::EFormat::RGBA, Types::EPixelDataType::UNSIGNED_BYTE);

	m_emptyTextureCube.Allocate(kEmptyTextureDesc);
	m_emptyTextureCube.Upload(kBlackPixel.data(), Types::EFormat::RGBA, Types::EPixelDataType::UNSIGNED_BYTE);
}

void WpRendering::Core::ABaseRenderer::BeginFrame(const Data::FrameDescriptor& p_frameDescriptor)
{
	ZoneScoped;

	WPASSERT(!s_isDrawing, "Cannot call BeginFrame() when previous frame hasn't finished.");
	WPASSERT(p_frameDescriptor.IsValid(), "Invalid FrameDescriptor!");

	m_previousMaterialSignature.reset();

	m_frameDescriptor = p_frameDescriptor;

	if (p_frameDescriptor.outputBuffer)
	{
		p_frameDescriptor.outputBuffer.value().Bind();
	}

	m_basePipelineState = m_driver.CreatePipelineState();
	SetViewport(0, 0, p_frameDescriptor.renderWidth, p_frameDescriptor.renderHeight);

	Clear(
		p_frameDescriptor.camera->GetClearColorBuffer(),
		p_frameDescriptor.camera->GetClearDepthBuffer(),
		p_frameDescriptor.camera->GetClearStencilBuffer(),
		{ p_frameDescriptor.camera.value().GetClearColor(), 1.0f }
	);

	p_frameDescriptor.camera->CacheMatrices(p_frameDescriptor.renderWidth, p_frameDescriptor.renderHeight);

	m_isDrawing = true;
	s_isDrawing.store(true);
}

void WpRendering::Core::ABaseRenderer::EndFrame()
{
	ZoneScoped;

	WPASSERT(s_isDrawing, "Cannot call EndFrame() before calling BeginFrame()");

	if (m_frameDescriptor.outputBuffer)
	{
		m_frameDescriptor.outputBuffer.value().Unbind();
	}

	m_isDrawing = false;
	s_isDrawing.store(false);
}

const WpRendering::Data::FrameDescriptor& WpRendering::Core::ABaseRenderer::GetFrameDescriptor() const
{
	WPASSERT(m_isDrawing, "Cannot call GetFrameDescriptor() outside of a frame");
	return m_frameDescriptor;
}

WpRendering::Data::PipelineState WpRendering::Core::ABaseRenderer::CreatePipelineState() const
{
	return m_basePipelineState;
}

bool WpRendering::Core::ABaseRenderer::IsDrawing() const
{
	return m_isDrawing;
}

void WpRendering::Core::ABaseRenderer::SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height)
{
	m_driver.SetViewport(p_x, p_y, p_width, p_height);
}

void WpRendering::Core::ABaseRenderer::Clear(
	bool p_colorBuffer,
	bool p_depthBuffer,
	bool p_stencilBuffer,
	const WpMaths::FVector4& p_color
)
{
	ZoneScoped;
	m_driver.Clear(p_colorBuffer, p_depthBuffer, p_stencilBuffer, p_color);
}

void WpRendering::Core::ABaseRenderer::Blit(
	WpRendering::Data::PipelineState p_pso,
	Graphics::Framebuffer& p_src,
	Graphics::Framebuffer& p_dst,
	WpRendering::Data::Material& p_material,
	WpRendering::Settings::EBlitFlags p_flags
)
{
	ZoneScoped;

	const auto [srcWidth, srcHeight] = p_src.GetSize();

	if (WpRendering::Settings::IsFlagSet(WpRendering::Settings::EBlitFlags::RESIZE_DST_TO_MATCH_SRC, p_flags))
	{
		p_dst.Resize(srcWidth, srcHeight);
	}

	if (WpRendering::Settings::IsFlagSet(WpRendering::Settings::EBlitFlags::FILL_INPUT_TEXTURE, p_flags))
	{
		auto* colorTex = p_src.GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::COLOR);
		WPASSERT(colorTex != nullptr, "Invalid color attachment");
		p_material.SetProperty("_InputTexture", colorTex);
	}

	WpRendering::Entities::Drawable blit;
	blit.mesh = m_unitQuad;
	blit.material = p_material;

	if (WpRendering::Settings::IsFlagSet(WpRendering::Settings::EBlitFlags::USE_MATERIAL_STATE_MASK, p_flags))
	{
		blit.stateMask = p_material.GenerateStateMask();
	}
	else
	{
		blit.stateMask.depthWriting = false;
		blit.stateMask.colorWriting = true;
		blit.stateMask.blendable = false;
		blit.stateMask.frontfaceCulling = false;
		blit.stateMask.backfaceCulling = false;
		blit.stateMask.depthTest = false;
	}

	p_dst.Bind();

	if (WpRendering::Settings::IsFlagSet(WpRendering::Settings::EBlitFlags::UPDATE_VIEWPORT_SIZE, p_flags))
	{
		const auto [dstWidth, dstHeight] = p_dst.GetSize();
		SetViewport(0, 0, dstWidth, dstHeight);
	}

	DrawEntity(p_pso, blit);
	p_dst.Unbind();
}

bool WpRendering::Core::ABaseRenderer::IsDrawable(const Entities::Drawable& p_drawable) const
{
	return
		p_drawable.mesh &&
		p_drawable.material &&
		p_drawable.material->IsValid()&&
		p_drawable.material->SupportsProjectionMode(m_frameDescriptor.camera->GetProjectionMode()) &&
		p_drawable.material->GetGPUInstances() > 0;
}

void WpRendering::Core::ABaseRenderer::DrawEntity(
	WpRendering::Data::PipelineState p_pso,
	const Entities::Drawable& p_drawable
)
{
	ZoneScoped;

	WPASSERT(IsDrawable(p_drawable), "Submitted an entity that isn't properly configured!");

	p_pso.depthWriting = p_drawable.stateMask.depthWriting;
	p_pso.colorWriting.mask = p_drawable.stateMask.colorWriting ? 0xFF : 0x00;
	p_pso.blending = p_drawable.stateMask.blendable;
	p_pso.culling = p_drawable.stateMask.frontfaceCulling || p_drawable.stateMask.backfaceCulling;
	p_pso.depthTest = p_drawable.stateMask.depthTest;

	if (p_pso.culling)
	{
		if (p_drawable.stateMask.backfaceCulling && p_drawable.stateMask.frontfaceCulling)
		{
			p_pso.cullFace = Types::ECullFace::FRONT_AND_BACK;
		}
		else
		{
			p_pso.cullFace =
				p_drawable.stateMask.backfaceCulling ?
				Types::ECullFace::BACK :
				Types::ECullFace::FRONT;
		}
	}

	const auto signature = p_drawable.material->Bind(
		p_drawable.pass,
		p_drawable.featureSetOverride.has_value() ?
			WpTools::Utils::OptRef<const Data::FeatureSet>(p_drawable.featureSetOverride.value()) :
			std::nullopt,
		&m_emptyTexture2D,
		&m_emptyTextureCube,
		m_previousMaterialSignature
	);

	const bool uploadStableProperties = !m_previousMaterialSignature.has_value() || signature.stablePropertySignature != m_previousMaterialSignature->stablePropertySignature;
	const bool uploadSingleUseProperties = !m_previousMaterialSignature.has_value() || signature.singleUsePropertySignature != m_previousMaterialSignature->singleUsePropertySignature;

	if (uploadStableProperties || uploadSingleUseProperties)
	{
		p_drawable.material->UploadProperties(
			uploadStableProperties,
			uploadSingleUseProperties,
			&m_emptyTexture2D,
			&m_emptyTextureCube
		);
	}

	m_previousMaterialSignature = signature;

	m_driver.Draw(
		p_pso,
		p_drawable.mesh.value(),
		p_drawable.primitiveMode,
		p_drawable.material->GetGPUInstances()
	);

	p_drawable.material->Unbind();
}
