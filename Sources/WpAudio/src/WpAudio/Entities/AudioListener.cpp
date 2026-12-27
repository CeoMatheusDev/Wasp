/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpAudio/Entities/AudioListener.h>

WpTools::Eventing::Event<WpAudio::Entities::AudioListener&>	WpAudio::Entities::AudioListener::CreatedEvent;
WpTools::Eventing::Event<WpAudio::Entities::AudioListener&>	WpAudio::Entities::AudioListener::DestroyedEvent;

WpAudio::Entities::AudioListener::AudioListener(WpTools::Utils::OptRef<WpMaths::FTransform> p_transform) :
	m_transform(p_transform)
{
	CreatedEvent.Invoke(*this);
}

WpAudio::Entities::AudioListener::~AudioListener()
{
	DestroyedEvent.Invoke(*this);
}

WpMaths::FTransform& WpAudio::Entities::AudioListener::GetTransform()
{
	return m_transform;
}

void WpAudio::Entities::AudioListener::SetEnabled(bool p_enable)
{
	m_enabled = p_enable;
}

bool WpAudio::Entities::AudioListener::IsEnabled() const
{
	return m_enabled;
}
