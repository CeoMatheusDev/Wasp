/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <memory>
#include <optional>

#include <WpAudio/Data/SoundHandle.h>
#include <WpAudio/Data/SoundInstance.h>
#include <WpAudio/Resources/Sound.h>
#include <WpAudio/Settings/EAttenuationModel.h>
#include <WpMaths/FVector3.h>
#include <WpMaths/FTransform.h>
#include <WpTools/Eventing/Event.h>
#include <WpTools/Utils/OptRef.h>
#include <WpTools/Utils/ReferenceOrValue.h>

namespace WpAudio::Core { class AudioEngine; }

namespace WpAudio::Entities
{
	/**
	* An audio source is an entity that can play a sound in a 3D space.
	*/
	class AudioSource
	{
	public:
		/**
		* AudioSource constructor (Internal transform management)
		* @param p_engine
		* @param p_transform
		*/
		AudioSource(
			Core::AudioEngine& p_engine,
			WpTools::Utils::OptRef<WpMaths::FTransform> p_transform = std::nullopt
		);

		/**
		* AudioSource destructor
		*/
		~AudioSource();

		/**
		* Returns the AudioSource transform
		*/
		const WpMaths::FTransform& GetTransform();

		/**
		* Apply every AudioSource settings to the currently tracked sound
		*/
		void ApplySourceSettingsToTrackedSound();

		/**
		* Returns true if the audio source has a sound instance
		*/
		bool HasSound() const;

		/**
		* Returns true if the audio source is currently playing
		*/
		bool IsPlaying() const;

		/**
		* Retrurns true if the audio source is currently paused
		*/
		bool IsPaused() const;

		/**
		* Returns the currently tracked sound if any, or nullptr
		*/
		std::weak_ptr<Data::SoundInstance> GetSoundInstance() const;

		/**
		* Defines the audio source volume
		* @param p_volume
		*/
		void SetVolume(float p_volume);

		/**
		* Defines the audio source pan (Left / Right)
		* @param p_pan
		*/
		void SetPan(float p_pan);

		/**
		* Defines if the audio source should loop
		* @param p_looped
		*/
		void SetLooped(bool p_looped);

		/**
		* Defines the audio source pitch (= frequency or playback speed)
		* @param p_pitch
		*/
		void SetPitch(float p_pitch);

		/**
		* Defines if the audio source should be spatialized or not
		* @param p_value
		*/
		void SetSpatial(bool p_value);

		/**
		* Defines the audio source attenuation threshold (Minimum distance before applying sound attenuation)
		* @param p_distance
		*/
		void SetAttenuationThreshold(float p_distance);

		/**
		* Defines the spatial attenuation model applied beyond the attenuation threshold
		* @param p_model
		* @param p_factor Model-specific factor (default 1.0)
		*/
		void SetAttenuationModel(Settings::EAttenuationModel p_model, float p_factor = 1.0f);

		/**
		* Defines the velocity of the source in world space, used for the Doppler effect
		* @param p_velocity
		*/
		void SetVelocity(const WpMaths::FVector3& p_velocity);

		/**
		* Returns the audio source volume
		*/
		float GetVolume() const;

		/**
		* Returns the audio source pan (Left / Right)
		*/
		float GetPan() const;

		/**
		* Returns if the audio source is looping
		*/
		bool IsLooped() const;

		/**
		* Returns the audio source pitch (= frequency or playback speed)
		*/
		float GetPitch() const;

		/**
		* Returns true if the audio source is spatialized
		*/
		bool IsSpatial() const;

		/**
		* Returns the audio source attenuation threshold (Minimum distance before applying sound attenuation)
		*/
		float GetAttenuationThreshold() const;

		/**
		* Returns the spatial attenuation model applied beyond the attenuation threshold
		*/
		Settings::EAttenuationModel GetAttenuationModel() const;

		/**
		* Returns the factor of the spatial attenuation model
		*/
		float GetAttenuationFactor() const;

		/**
		* Returns the velocity of the source in world space (Doppler effect; zero by default)
		*/
		const WpMaths::FVector3& GetVelocity() const;

		/**
		* Play the given sound
		* @param p_sound
		*/
		void Play(const Resources::Sound& p_sound);

		/**
		* Resume the audio source
		*/
		void Resume();

		/**
		* Pause the audio source
		*/
		void Pause();

		/**
		* Stop the audio source
		*/
		void Stop();

		/**
		* Update the audio source
		*/
		void Update();

	public:
		static WpTools::Eventing::Event<AudioSource&> CreatedEvent;
		static WpTools::Eventing::Event<AudioSource&> DestroyedEvent;

	private:
		Core::AudioEngine& m_engine;
		WpTools::Utils::ReferenceOrValue<WpMaths::FTransform> m_transform;
		std::shared_ptr<Data::SoundInstance> m_instance;

		// Sound settings
		bool m_spatial = false;
		float m_volume = 1.0f;
		float m_pan = 0.0f;
		bool m_looped = false;
		float m_pitch = 1.0f;
		float m_attenuationThreshold = 1.0f;
		Settings::EAttenuationModel m_attenuationModel = Settings::EAttenuationModel::EXPONENTIAL_DISTANCE;
		float m_attenuationFactor = 1.0f;
		WpMaths::FVector3 m_velocity = WpMaths::FVector3::Zero;
	};
}