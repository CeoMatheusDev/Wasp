/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpRendering/Core/CompositeRenderer.h"
#include "WpRendering/Features/ARenderFeature.h"
#include "WpRendering/Data/FrameInfo.h"

namespace WpRendering::Features
{
	class FrameInfoRenderFeature : public WpRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		FrameInfoRenderFeature(
			WpRendering::Core::CompositeRenderer& p_renderer,
			WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Destructor
		*/
		virtual ~FrameInfoRenderFeature();

		/**
		* Return a reference to the last frame info
		* @note Will throw an error if called during the rendering of a frame
		*/
		const WpRendering::Data::FrameInfo& GetFrameInfo() const;

	protected:
		virtual void OnBeginFrame(const Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnEndFrame() override;
		virtual void OnAfterDraw(const WpRendering::Entities::Drawable& p_drawable) override;

	private:
		bool m_isFrameInfoDataValid;
		WpRendering::Data::FrameInfo m_frameInfo;
		WpTools::Eventing::ListenerID m_postDrawListener;
	};
}
