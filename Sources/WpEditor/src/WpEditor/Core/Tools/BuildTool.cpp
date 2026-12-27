/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <utility>

#include <WpDebug/Logger.h>
#include <WpEditor/Core/EditorEventBus.h>
#include <WpEditor/Core/EditorEvents.h>
#include <WpEditor/Core/EditorToolHost.h>
#include <WpEditor/Core/Tools/BuildTool.h>

std::string WpEditor::Core::Tools::BuildTool::GetName() const
{
	return std::string{ kToolName };
}

std::string WpEditor::Core::Tools::BuildTool::GetCategory() const
{
	return "Pipeline";
}

int WpEditor::Core::Tools::BuildTool::GetPriority() const
{
	return 10;
}

void WpEditor::Core::Tools::BuildTool::OnAttach(EditorToolHost& p_host)
{
	m_host = &p_host;
}

void WpEditor::Core::Tools::BuildTool::OnDetach()
{
	m_host = nullptr;
}

bool WpEditor::Core::Tools::BuildTool::Build(
	const WpCore::BuildSystem::BuildSettings& p_settings,
	WpCore::AssetSystem::AssetDatabase* p_assetDatabase
)
{
	if (m_building)
	{
		WPLOG_WARNING("A build is already running.");
		return false;
	}

	m_context = WpCore::BuildSystem::BuildContext{};
	m_context.settings = p_settings;
	m_context.assetDatabase = p_assetDatabase;
	m_context.progressCallback = [](const WpCore::BuildSystem::BuildReport& p_report)
	{
		if (p_report.GetStages().empty())
		{
			return;
		}

		const auto& stage = p_report.GetStages().back();
		WPLOG_INFO(
			std::string{ "Build stage \"" } + stage.name + "\": " +
			std::string{ WpCore::BuildSystem::GetBuildStageStatusName(stage.status) }
		);
	};

	WPLOG_INFO("Build started: " + p_settings.projectName + " -> " + p_settings.outputDirectory.string());

	m_building = true;
	const bool succeeded = m_pipeline.Run(m_context);
	m_building = false;
	m_hasReport = true;

	for (const auto& error : m_context.report.GetMessages(WpCore::BuildSystem::EBuildMessageSeverity::ERROR))
	{
		WPLOG_ERROR("[" + error.stage + "] " + error.message);
	}

	for (const auto& warning : m_context.report.GetMessages(WpCore::BuildSystem::EBuildMessageSeverity::WARNING))
	{
		WPLOG_WARNING("[" + warning.stage + "] " + warning.message);
	}

	if (m_host)
	{
		m_host->events.Publish(BuildFinishedEvent{ &m_context.report, succeeded });
	}

	return succeeded;
}

bool WpEditor::Core::Tools::BuildTool::IsBuilding() const
{
	return m_building;
}

bool WpEditor::Core::Tools::BuildTool::HasReport() const
{
	return m_hasReport;
}

const WpCore::BuildSystem::BuildReport& WpEditor::Core::Tools::BuildTool::GetLastReport() const
{
	return m_context.report;
}

void WpEditor::Core::Tools::BuildTool::SetLastReport(WpCore::BuildSystem::BuildReport p_report)
{
	m_context.report = std::move(p_report);
	m_hasReport = true;
}

void WpEditor::Core::Tools::BuildTool::ClearReport()
{
	m_context.report = WpCore::BuildSystem::BuildReport{};
	m_hasReport = false;
}
