/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <soloud.h>
#include <soloud_wav.h>

#include <WpAudio/Core/AudioEngine.h>
#include <WpAudio/Entities/AudioSource.h>
#include <WpDebug/Assertion.h>

WpTools::Eventing::Event<WpAudio::Entities::AudioSource&> WpAudio::Entities::AudioSource::CreatedEvent;
WpTools::Eventing::Event<WpAudio::Entities::AudioSource&> WpAudio::Entities::AudioSource::DestroyedEvent;

WpAudio::Entities::AudioSource::AudioSource(Core::AudioEngine& p_engine, WpTools::Utils::OptRef<WpMaths::FTransform> p_transform) :
	m_engine(p_engine),
	m_transform(p_transform)
{
	CreatedEvent.Invoke(*this);
}

WpAudio::Entities::AudioSource::~AudioSource()
{
	Stop();
	DestroyedEvent.Invoke(*this);
}

const WpMaths::FTransform& WpAudio::Entities::AudioSource::GetTransform()
{
	return m_transform;
}

void WpAudio::Entities::AudioSource::ApplySourceSettingsToTrackedSound()
{
	m_instance->SetVolume(m_volume);
	m_instance->SetPan(m_pan);
	m_instance->SetLooped(m_looped);
	m_instance->SetPitch(m_pitch);
	m_instance->SetAttenuationThreshold(m_attenuationThreshold);
	m_instance->SetAttenuationModel(m_attenuationModel, m_attenuationFactor);
}

bool WpAudio::Entities::AudioSource::HasSound() const
{
	return m_instance && m_instance->IsValid();
}

bool WpAudio::Entities::AudioSource::IsPlaying() const
{
	return HasSound() && !IsPaused();
}

void WpAudio::Entities::AudioSource::SetSpatial(bool p_value)
{
	m_spatial = p_value;
	// TODO: Cannot currently change the spatialization mode of a sound instance
}

void WpAudio::Entities::AudioSource::SetAttenuationThreshold(float p_distance)
{
	m_attenuationThreshold = p_distance;

	if (HasSound())
	{
		m_instance->SetAttenuationThreshold(m_attenuationThreshold);
	}
}

void WpAudio::Entities::AudioSource::SetAttenuationModel(Settings::EAttenuationModel p_model, float p_factor)
{
	m_attenuationModel = p_model;
	m_attenuationFactor = p_factor;

	if (HasSound())
	{
		m_instance->SetAttenuationModel(m_attenuationModel, m_attenuationFactor);
	}
}

void WpAudio::Entities::AudioSource::SetVelocity(const WpMaths::FVector3& p_velocity)
{
	m_velocity = p_velocity;
}

void WpAudio::Entities::AudioSource::SetVolume(float p_volume)
{
	m_volume = p_volume;

	if (HasSound())
	{
		m_instance->SetVolume(m_volume);
	}
}

void WpAudio::Entities::AudioSource::SetPan(float p_pan)
{
	m_pan = p_pan;

	if (HasSound())
	{
		m_instance->SetPan(m_pan);
	}
}

void WpAudio::Entities::AudioSource::SetLooped(bool p_looped)
{
	m_looped = p_looped;

	if (HasSound())
	{
		m_instance->SetLooped(p_looped);
	}
}

void WpAudio::Entities::AudioSource::SetPitch(float p_pitch)
{
	m_pitch = p_pitch;

	if (HasSound())
	{
		m_instance->SetPitch(p_pitch);
	}
}

bool WpAudio::Entities::AudioSource::IsPaused() const
{
	WPASSERT(HasSound(), "Cannot check if the sound is paused if no sound is currently being tracked");
	return m_instance->IsPaused();
}

std::weak_ptr<WpAudio::Data::SoundInstance> WpAudio::Entities::AudioSource::GetSoundInstance() const
{
	return m_instance;
}

bool WpAudio::Entities::AudioSource::IsSpatial() const
{
	return m_spatial;
}

float WpAudio::Entities::AudioSource::GetAttenuationThreshold() const
{
	return m_attenuationThreshold;
}

WpAudio::Settings::EAttenuationModel WpAudio::Entities::AudioSource::GetAttenuationModel() const
{
	return m_attenuationModel;
}

float WpAudio::Entities::AudioSource::GetAttenuationFactor() const
{
	return m_attenuationFactor;
}

const WpMaths::FVector3& WpAudio::Entities::AudioSource::GetVelocity() const
{
	return m_velocity;
}

float WpAudio::Entities::AudioSource::GetVolume() const
{
	return m_volume;
}

float WpAudio::Entities::AudioSource::GetPan() const
{
	return m_pan;
}

bool WpAudio::Entities::AudioSource::IsLooped() const
{
	return m_looped;
}

float WpAudio::Entities::AudioSource::GetPitch() const
{
	return m_pitch;
}

void WpAudio::Entities::AudioSource::Play(const Resources::Sound& p_sound)
{
	Stop();

	if (m_spatial)
	{
		m_instance = m_engine.Play3D(
			p_sound,
			m_transform->GetWorldPosition(),
			m_velocity,
			m_volume,
			true
		);

		if (m_instance)
		{
			m_instance->SetAttenuationThreshold(m_attenuationThreshold);
			m_instance->SetAttenuationModel(m_attenuationModel, m_attenuationFactor);

			// Potentially expensive? But necessary so that the settings set above are applied.
			// Otherwise some spatialized sounds may play without attenuation until the next update.
			// This isn't ideal, but I couldn't find a better way to do it (no `update3dAudio` for a single sound instance).
			m_engine.GetBackend().update3dAudio();
		}
	}
	else
	{
		m_instance = m_engine.Play2D(p_sound, m_pan, m_volume, true);
	}

	if (m_instance)
	{
		m_instance->SetLooped(m_looped);
		m_instance->SetPitch(m_pitch);
		m_instance->Play();
	}
}

void WpAudio::Entities::AudioSource::Resume()
{
	if (HasSound())
	{
		m_instance->Play();
	}
}

void WpAudio::Entities::AudioSource::Pause()
{
	if (HasSound())
	{
		m_instance->Pause();
	}
}

void WpAudio::Entities::AudioSource::Stop()
{
	if (HasSound())
	{
		m_instance->Stop();
	}
}

void WpAudio::Entities::AudioSource::Update()
{
	if (HasSound() && m_instance->IsSpatial())
	{
		m_instance->SetSpatialParameters(
			m_transform->GetWorldPosition(),
			m_velocity
		);
	}
}
