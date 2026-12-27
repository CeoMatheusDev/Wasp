/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once


#include <WpAudio/Entities/AudioSource.h>

#include <WpMaths/FTransform.h>
#include <WpMaths/FVector3.h>

namespace WpAudio::Entities
{
	/**
	* Represents the ears of your application.
	* You can have multiple ones but only the last created will be considered by the AudioEngine
	*/
	class AudioListener
	{
	public:
		/**
		* AudioListener constructor
		* @param p_transform
		*/
		AudioListener(WpTools::Utils::OptRef<WpMaths::FTransform> p_transform = std::nullopt);

		/**
		* AudioListener destructor
		*/
		~AudioListener();

		/**
		* Returns the AudioListener FTransform
		*/
		WpMaths::FTransform& GetTransform();

		/**
		* Enable or disable the audio listener
		* @param p_enable
		*/
		void SetEnabled(bool p_enable);

		/**
		* Returns true if the audio listener is enabled
		*/
		bool IsEnabled() const;

	private:
		WpTools::Utils::ReferenceOrValue<WpMaths::FTransform> m_transform;
		bool m_enabled = true;

	public:
		static WpTools::Eventing::Event<AudioListener&>	CreatedEvent;
		static WpTools::Eventing::Event<AudioListener&>	DestroyedEvent;
	};
}