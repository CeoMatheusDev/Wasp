/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <format>
#include <ranges>

#include <soloud.h>
#include <soloud_wav.h>

#include <WpAudio/Core/AudioEngine.h>
#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>

WpAudio::Core::AudioEngine::AudioEngine()
{
	m_backend = std::make_unique<SoLoud::Soloud>();

	// If initialization failed
	if (m_backend->init() != SoLoud::SOLOUD_ERRORS::SO_NO_ERROR)
	{
		WPLOG_ERROR("Failed to initialize the audio engine. Playback requests will be ignored.");
		m_backend.reset();
		return;
	}

	using AudioSourceReceiver = void(AudioEngine::*)(WpAudio::Entities::AudioSource&);
	using AudioListenerReceiver = void(AudioEngine::*)(WpAudio::Entities::AudioListener&);

	m_audioSourceCreatedListenerID = Entities::AudioSource::CreatedEvent +=
		std::bind(static_cast<AudioSourceReceiver>(&AudioEngine::Consider), this, std::placeholders::_1);
	m_audioSourceDestroyedListenerID = Entities::AudioSource::DestroyedEvent +=
		std::bind(static_cast<AudioSourceReceiver>(&AudioEngine::Unconsider), this, std::placeholders::_1);
	m_audioListenerCreatedListenerID = Entities::AudioListener::CreatedEvent +=
		std::bind(static_cast<AudioListenerReceiver>(&AudioEngine::Consider), this, std::placeholders::_1);
	m_audioListenerDestroyedListenerID = Entities::AudioListener::DestroyedEvent +=
		std::bind(static_cast<AudioListenerReceiver>(&AudioEngine::Unconsider), this, std::placeholders::_1);
}

WpAudio::Core::AudioEngine::~AudioEngine()
{
	if (m_audioSourceCreatedListenerID.has_value())
	{
		Entities::AudioSource::CreatedEvent.RemoveListener(m_audioSourceCreatedListenerID.value());
	}

	if (m_audioSourceDestroyedListenerID.has_value())
	{
		Entities::AudioSource::DestroyedEvent.RemoveListener(m_audioSourceDestroyedListenerID.value());
	}

	if (m_audioListenerCreatedListenerID.has_value())
	{
		Entities::AudioListener::CreatedEvent.RemoveListener(m_audioListenerCreatedListenerID.value());
	}

	if (m_audioListenerDestroyedListenerID.has_value())
	{
		Entities::AudioListener::DestroyedEvent.RemoveListener(m_audioListenerDestroyedListenerID.value());
	}

	if (IsValid())
	{
		m_backend->deinit();
	}
}

bool WpAudio::Core::AudioEngine::IsValid() const
{
	return m_backend.operator bool();
}

void WpAudio::Core::AudioEngine::Update()
{
	if (!IsValid())
	{
		return;
	}

	for (const auto& source : m_audioSources)
	{
		source.get().Update();
	}

	// Defines the listener position using the last listener created (If any)
	const auto listener = FindMainListener();

	if (listener.has_value())
	{
		const auto& transform = listener->GetTransform();
		const auto& pos = transform.GetWorldPosition();
		const auto at = transform.GetWorldForward() * -1.0f;
		m_backend->set3dListenerPosition(pos.x, pos.y, pos.z);
		m_backend->set3dListenerAt(at.x, at.y, at.z);
	}
	else
	{
		m_backend->set3dListenerPosition(0.0f, 0.0f, 0.0f);
		m_backend->set3dListenerAt(0.0f, 0.0f, -1.0f);
	}

	m_backend->update3dAudio();
}

void WpAudio::Core::AudioEngine::Suspend()
{
	for (auto& audioSourceRef : m_audioSources)
	{
		auto& source = audioSourceRef.get();
		if (source.HasSound() && !source.IsPaused())
		{
			m_suspendedAudioSources.push_back(audioSourceRef);
			source.Pause();
		}
	}

	m_suspended = true;
}

void WpAudio::Core::AudioEngine::Unsuspend()
{
	for (auto& audioSourceRef : m_audioSources)
	{
		auto& source = audioSourceRef.get();
		if (source.HasSound() && source.IsPaused())
		{
			source.Resume();
		}
	}

	m_suspendedAudioSources.clear();
	m_suspended = false;
}

bool WpAudio::Core::AudioEngine::IsSuspended() const
{
	return m_suspended;
}

std::shared_ptr<WpAudio::Data::SoundInstance> WpAudio::Core::AudioEngine::Play2D(const Resources::Sound& p_sound, float p_pan, std::optional<float> p_volume, bool p_startPaused)
{
	if (!IsValid())
	{
		WPLOG_WARNING(std::format("Unable to play {}. Audio engine is not valid", p_sound.path));
		return {};
	}

	const auto handle = m_backend->play(
		*p_sound.audioData,
		p_volume.value_or(-1.0f),
		p_pan,
		p_startPaused
	);

	return std::make_shared<Data::SoundInstance>(
		*m_backend,
		handle,
		false
	);
}

std::shared_ptr<WpAudio::Data::SoundInstance> WpAudio::Core::AudioEngine::Play3D(
	const Resources::Sound& p_sound,
	const WpMaths::FVector3& p_position,
	const WpMaths::FVector3& p_velocity,
	std::optional<float> p_volume,
	bool p_startPaused
)
{
	if (!IsValid())
	{
		WPLOG_WARNING(std::format("Unable to play {}. Audio engine is not valid", p_sound.path));
		return {};
	}

	const auto handle = m_backend->play3d(
		*p_sound.audioData,
		p_position.x, p_position.y, p_position.z,
		p_velocity.x, p_velocity.y, p_velocity.z,
		p_volume.value_or(-1.0f),
		p_startPaused
	);

	return std::make_shared<Data::SoundInstance>(
		*m_backend,
		handle,
		true
	);
}

WpTools::Utils::OptRef<WpAudio::Entities::AudioListener> WpAudio::Core::AudioEngine::FindMainListener(bool p_includeDisabled) const
{
	for (auto& listener : m_audioListeners | std::views::reverse)
	{
		if (p_includeDisabled || listener.get().IsEnabled())
		{
			return listener.get();
		}
	}

	return std::nullopt;
}

SoLoud::Soloud& WpAudio::Core::AudioEngine::GetBackend() const
{
	WPASSERT(IsValid(), "Audio engine is not valid");
	return *m_backend;
}

void WpAudio::Core::AudioEngine::Consider(WpAudio::Entities::AudioSource & p_audioSource)
{
	m_audioSources.push_back(std::ref(p_audioSource));
}

void WpAudio::Core::AudioEngine::Consider(WpAudio::Entities::AudioListener & p_audioListener)
{
	m_audioListeners.push_back(std::ref(p_audioListener));
}

void WpAudio::Core::AudioEngine::Unconsider(WpAudio::Entities::AudioSource & p_audioSource)
{
	auto found = std::find_if(m_audioSources.begin(), m_audioSources.end(), [&p_audioSource](std::reference_wrapper<Entities::AudioSource> element)
	{
		return std::addressof(p_audioSource) == std::addressof(element.get());
	});

	if (found != m_audioSources.end())
		m_audioSources.erase(found);

	if (m_suspended)
	{
		auto found = std::find_if(m_suspendedAudioSources.begin(), m_suspendedAudioSources.end(), [&p_audioSource](std::reference_wrapper<Entities::AudioSource> element)
		{
			return std::addressof(p_audioSource) == std::addressof(element.get());
		});

		if (found != m_suspendedAudioSources.end())
			m_suspendedAudioSources.erase(found);
	}
}

void WpAudio::Core::AudioEngine::Unconsider(WpAudio::Entities::AudioListener & p_audioListener)
{
	auto found = std::find_if(m_audioListeners.begin(), m_audioListeners.end(), [&p_audioListener](std::reference_wrapper<Entities::AudioListener> element)
	{
		return std::addressof(p_audioListener) == std::addressof(element.get());
	});

	if (found != m_audioListeners.end())
		m_audioListeners.erase(found);
}
