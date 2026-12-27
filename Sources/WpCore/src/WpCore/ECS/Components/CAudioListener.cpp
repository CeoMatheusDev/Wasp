/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CAudioListener.h>

WpCore::ECS::Components::CAudioListener::CAudioListener(ECS::Actor& p_owner) :
	AComponent(p_owner),
	m_audioListener(owner.transform.GetFTransform())
{
	m_audioListener.SetEnabled(false);
}

std::string WpCore::ECS::Components::CAudioListener::GetName()
{
	return "Audio Listener";
}

std::string WpCore::ECS::Components::CAudioListener::GetTypeName()
{
	return std::string{ComponentTraits<CAudioListener>::Name};
}

void WpCore::ECS::Components::CAudioListener::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
}

void WpCore::ECS::Components::CAudioListener::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
}

void WpCore::ECS::Components::CAudioListener::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{

}

void WpCore::ECS::Components::CAudioListener::OnEnable()
{
	m_audioListener.SetEnabled(true);
}

void WpCore::ECS::Components::CAudioListener::OnDisable()
{
	m_audioListener.SetEnabled(false);
}
