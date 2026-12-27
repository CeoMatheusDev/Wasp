/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpAudio/Resources/Sound.h>

#include <soloud_wav.h>

WpAudio::Resources::Sound::Sound(const std::string& p_path, std::unique_ptr<SoLoud::Wav>&& p_audioData) :
	path(p_path),
	audioData(std::move(p_audioData))
{
}
