/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpAudio/Entities/AudioSource.h>
#include <WpAudio/Settings/EAttenuationModel.h>
#include <WpTools/Eventing/Event.h>

#include "WpCore/ECS/Components/AComponent.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* Represents an audio source. Its position in the world is important if the spatial sound settings is on
	*/
	class CAudioSource : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CAudioSource(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Defines the sound to play on the audio source
		* @param p_sound
		*/
		void SetSound(WpAudio::Resources::Sound* p_sound);

		/**
		* Defines if the audio source should autoplay (Play sound on enable)
		*/
		void SetAutoplay(bool p_autoplay);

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
		void SetAttenuationModel(WpAudio::Settings::EAttenuationModel p_model, float p_factor = 1.0f);

		/**
		* Returns the sound attached to the audio source
		*/
		WpAudio::Resources::Sound* GetSound() const;

		/**
		* Returns true if the audio source should call "Play" OnEnable
		*/
		bool IsAutoplayed() const;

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
		* Returns true if the audio source is currently playing
		*/
		bool IsPlaying() const;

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
		WpAudio::Settings::EAttenuationModel GetAttenuationModel() const;

		/**
		* Returns the factor of the spatial attenuation model
		*/
		float GetAttenuationFactor() const;

		/**
		* Play the audio source attached sound
		*/
		void Play();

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
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(WpUI::Internal::WidgetContainer& p_root) override;

	private:
		virtual void OnUpdate(float p_deltaTime) override;
		virtual void OnEnable() override;
		virtual void OnDisable() override;

	private:
		WpAudio::Resources::Sound* m_sound = nullptr;
		WpAudio::Entities::AudioSource m_audioSource;
		bool m_autoPlay = false;

		// Used to derive the world-space velocity fed to the audio source
		// (Doppler effect) from the frame-to-frame position delta.
		WpMaths::FVector3 m_previousPosition = WpMaths::FVector3::Zero;
		bool m_hasPreviousPosition = false;
	};

	template<>
	struct ComponentTraits<WpCore::ECS::Components::CAudioSource>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CAudioSource";
	};
}