/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tinyxml2.h>

#include <format>

#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CCamera.h>
#include <WpDebug/Logger.h>
#include <WpTools/Utils/PathParser.h>
#include <WpWindowing/Dialogs/MessageBox.h>

WpCore::SceneSystem::SceneManager::SceneManager(
	const std::string& p_sceneRootFolder,
	const std::string& p_engineAssetsFolder
) :
	m_sceneRootFolder(p_sceneRootFolder),
	m_engineAssetsFolder(p_engineAssetsFolder)
{
	LoadEmptyScene();
}

WpCore::SceneSystem::SceneManager::~SceneManager()
{
	UnloadCurrentScene();
}

void WpCore::SceneSystem::SceneManager::Update()
{
	if (m_delayedLoadCall)
	{
		m_delayedLoadCall();
		m_delayedLoadCall = 0;
	}

	/* Single point of the frame where actors marked for destruction are really deleted,
	 * shared by the editor and by the game. Collecting here instead of leaving it to each
	 * entry point is what makes Actor::Destroy() work outside the editor too. */
	if (m_currentScene)
	{
		m_currentScene->CollectGarbages();
	}
}

void WpCore::SceneSystem::SceneManager::LoadAndPlayDelayed(const std::string& p_path, bool p_absolute)
{
	m_delayedLoadCall = [this, p_path, p_absolute]
	{
		std::string previousSourcePath = GetCurrentSceneSourcePath();
		LoadScene(p_path, p_absolute);
		StoreCurrentSceneSourcePath(previousSourcePath);
		GetCurrentScene()->Play();
	};
}

void WpCore::SceneSystem::SceneManager::LoadEmptyScene()
{
	UnloadCurrentScene();
	m_currentScene.reset(new Scene(m_sceneRootFolder, m_engineAssetsFolder));
	SceneLoadEvent.Invoke();
}

void WpCore::SceneSystem::SceneManager::LoadDefaultScene()
{
	UnloadCurrentScene();
	m_currentScene.reset(new Scene(m_sceneRootFolder, m_engineAssetsFolder));
	m_currentScene->AddDefaultCamera();
	m_currentScene->AddDefaultLights();
	m_currentScene->AddDefaultReflections();
	m_currentScene->AddDefaultAtmosphere();
	m_currentScene->AddDefaultPostProcessStack();
	SceneLoadEvent.Invoke();
}

bool WpCore::SceneSystem::SceneManager::LoadScene(const std::string& p_path, bool p_absolute)
{
	std::filesystem::path path = 
		p_absolute ?
		std::filesystem::current_path() :
		std::filesystem::path{ m_sceneRootFolder };

	path /= WpTools::Utils::PathParser::MakeNonWindowsStyle(p_path);

	tinyxml2::XMLDocument doc;
	if (doc.LoadFile(path.string().c_str()) != tinyxml2::XMLError::XML_SUCCESS)
	{
		WPLOG_ERROR(std::format("Failed to load scene: {}", path.string()));
		return false;
	}

	if (LoadSceneFromMemory(doc))
	{
		StoreCurrentSceneSourcePath(path.string());
		return true;
	}

	return false;
}

bool WpCore::SceneSystem::SceneManager::LoadSceneFromMemory(tinyxml2::XMLDocument& p_doc)
{
	if (!p_doc.Error())
	{
		tinyxml2::XMLNode* root = p_doc.FirstChild();
		if (root)
		{
			tinyxml2::XMLNode* sceneNode = root->FirstChildElement("scene");
			if (sceneNode)
			{
				LoadEmptyScene();
				m_currentScene->OnDeserialize(p_doc, sceneNode);
				return true;
			}
		}
	}

	WpWindowing::Dialogs::MessageBox message("Scene loading failed", "The scene you are trying to load was not found or corrupted", WpWindowing::Dialogs::MessageBox::EMessageType::ERROR, WpWindowing::Dialogs::MessageBox::EButtonLayout::OK, true);
	return false;
}

void WpCore::SceneSystem::SceneManager::UnloadCurrentScene()
{
	if (m_currentScene)
	{
		m_currentScene.reset();
		SceneUnloadEvent.Invoke();
	}

	ForgetCurrentSceneSourcePath();
}

bool WpCore::SceneSystem::SceneManager::HasCurrentScene() const
{
	return m_currentScene != nullptr;
}

WpCore::SceneSystem::Scene* WpCore::SceneSystem::SceneManager::GetCurrentScene() const
{
	return m_currentScene.get();
}

std::string WpCore::SceneSystem::SceneManager::GetCurrentSceneSourcePath() const
{
	return m_currentSceneSourcePath;
}

bool WpCore::SceneSystem::SceneManager::IsCurrentSceneLoadedFromDisk() const
{
	return m_currentSceneLoadedFromPath;
}

void WpCore::SceneSystem::SceneManager::StoreCurrentSceneSourcePath(const std::string& p_path)
{
	m_currentSceneSourcePath = p_path;
	m_currentSceneLoadedFromPath = true;
	CurrentSceneSourcePathChangedEvent.Invoke(m_currentSceneSourcePath);
}

void WpCore::SceneSystem::SceneManager::ForgetCurrentSceneSourcePath()
{
	m_currentSceneSourcePath = "";
	m_currentSceneLoadedFromPath = false;
	CurrentSceneSourcePathChangedEvent.Invoke(m_currentSceneSourcePath);
}
