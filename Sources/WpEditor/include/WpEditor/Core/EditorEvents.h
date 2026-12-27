/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>

namespace WpCore::ECS
{
	class Actor;
}

namespace WpCore::BuildSystem
{
	class BuildReport;
}

namespace WpEditor::Core
{
	/**
	* Published when the selection of the editor changes.
	* Tools use it instead of reaching into the hierarchy panel.
	*/
	struct SelectionChangedEvent
	{
		WpCore::ECS::Actor* actor = nullptr;
	};

	/**
	* Published when a scene is loaded or saved.
	*/
	struct SceneEvent
	{
		std::string path;
	};

	/**
	* Published when the play mode changes.
	*/
	struct PlayModeEvent
	{
		bool playing = false;
	};

	/**
	* Published when an asset is imported, modified or removed.
	*/
	struct AssetEvent
	{
		std::string resourcePath;
		bool removed = false;
	};

	/**
	* Published when a build finishes.
	* The report belongs to the build tool and stays valid until the next build.
	*/
	struct BuildFinishedEvent
	{
		const WpCore::BuildSystem::BuildReport* report = nullptr;
		bool succeeded = false;
	};

	/**
	* Published when a project is opened.
	*/
	struct ProjectOpenedEvent
	{
		std::string projectPath;
	};
}
