/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>

#include <WpCore/BuildSystem/BuildPipeline.h>
#include <WpEditor/Core/IEditorTool.h>

namespace WpCore::AssetSystem
{
	class AssetDatabase;
}

namespace WpEditor::Core
{
	struct EditorToolHost;
}

namespace WpEditor::Core::Tools
{
	/**
	* Editor tool owning the build pipeline.
	*
	* Nothing else in the editor knows how a build works: the menu, the shortcuts or a future
	* command line panel just ask this tool to build. When the build finishes, the tool publishes
	* a BuildFinishedEvent on the editor event bus, which is how the build report panel and any
	* other listener get updated.
	*/
	class BuildTool final : public IEditorTool
	{
	public:
		/** Name of the tool in the registry */
		static constexpr std::string_view kToolName = "Build";

		std::string GetName() const override;
		std::string GetCategory() const override;
		int GetPriority() const override;

		void OnAttach(EditorToolHost& p_host) override;
		void OnDetach() override;

		/**
		* Runs the build pipeline.
		* @param p_settings
		* @param p_assetDatabase (Optional, used to validate references and resolve GUIDs)
		*/
		bool Build(
			const WpCore::BuildSystem::BuildSettings& p_settings,
			WpCore::AssetSystem::AssetDatabase* p_assetDatabase = nullptr
		);

		/**
		* Returns true while a build is running
		*/
		bool IsBuilding() const;

		/**
		* Returns true if a build has been executed at least once
		*/
		bool HasReport() const;

		/**
		* Returns the report of the last build
		*/
		const WpCore::BuildSystem::BuildReport& GetLastReport() const;

		/**
		* Replaces the last report (Used when a build is restored from disk)
		* @param p_report
		*/
		void SetLastReport(WpCore::BuildSystem::BuildReport p_report);

		/**
		* Forgets the last report
		*/
		void ClearReport();

	private:
		EditorToolHost* m_host = nullptr;
		WpCore::BuildSystem::BuildPipeline m_pipeline = WpCore::BuildSystem::BuildPipeline::CreateDefault();
		WpCore::BuildSystem::BuildContext m_context;
		bool m_hasReport = false;
		bool m_building = false;
	};
}
