/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/Rendering/SceneRenderer.h>

#include <WpGame/Core/Context.h>

#ifdef _DEBUG
#include <WpGame/Debug/DriverInfo.h>
#include <WpGame/Debug/FrameInfo.h>
#endif

#include <WpGame/Utils/FPSCounter.h>

#include <WpUI/Modules/Canvas.h>

namespace WpGame::Core
{
	/**
	* Handle the game logic
	*/
	class Game
	{
	public:
		/**
		* Create the game
		* @param p_context
		*/
		Game(Context& p_context);

		/**
		* Destroy the game
		*/
		~Game();

		/**
		* Pre-update of the game logic
		*/
		void PreUpdate();

		/**
		* Update the game logic
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

		/**
		* Post-update of the game logic
		*/
		void PostUpdate();

	private:
		WpGame::Core::Context& m_context;
		WpUI::Modules::Canvas m_canvas;

		WpCore::Rendering::SceneRenderer m_sceneRenderer;

		/* Debug elements */
		WpGame::Utils::FPSCounter	m_fpsCounter;

		#ifdef _DEBUG
		WpGame::Debug::DriverInfo	m_driverInfo;
		WpGame::Debug::FrameInfo	m_frameInfo;
		#endif

		#ifdef _DEBUG
		bool m_showDebugInformation = true;
		#else
		bool m_showDebugInformation = false;
		#endif
	};
}