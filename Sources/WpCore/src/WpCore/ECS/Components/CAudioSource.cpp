/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpAudio/Core/AudioEngine.h>

#include <WpCore/ECS/Components/CAudioSource.h>
#include <WpCore/ECS/Actor.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/SceneSystem/SceneManager.h>

#include <WpUI/Widgets/Plots/PlotLines.h>
#include <WpUI/Widgets/Drags/DragFloat.h>
#include <WpUI/Widgets/Selection/ComboBox.h>

WpCore::ECS::Components::CAudioSource::CAudioSource(ECS::Actor& p_owner) :
	AComponent(p_owner),
	m_audioSource(WpCore::Global::ServiceLocator::Get<WpAudio::Core::AudioEngine>(), owner.transform.GetFTransform())
{
}

std::string WpCore::ECS::Components::CAudioSource::GetName()
{
	return "Audio Source";
}

std::string WpCore::ECS::Components::CAudioSource::GetTypeName()
{
	return std::string{ComponentTraits<CAudioSource>::Name};
}

void WpCore::ECS::Components::CAudioSource::SetSound(WpAudio::Resources::Sound* p_sound)
{
	m_sound = p_sound;
}

void WpCore::ECS::Components::CAudioSource::SetAutoplay(bool p_autoplay)
{
	m_autoPlay = p_autoplay;
}

void WpCore::ECS::Components::CAudioSource::SetVolume(float p_volume)
{
	m_audioSource.SetVolume(p_volume);
}

void WpCore::ECS::Components::CAudioSource::SetPan(float p_pan)
{
	m_audioSource.SetPan(p_pan);
}

void WpCore::ECS::Components::CAudioSource::SetLooped(bool p_looped)
{
	m_audioSource.SetLooped(p_looped);
}

void WpCore::ECS::Components::CAudioSource::SetPitch(float p_pitch)
{
	m_audioSource.SetPitch(p_pitch);
}

void WpCore::ECS::Components::CAudioSource::SetSpatial(bool p_value)
{
	m_audioSource.SetSpatial(p_value);
}

void WpCore::ECS::Components::CAudioSource::SetAttenuationThreshold(float p_distance)
{
	m_audioSource.SetAttenuationThreshold(p_distance);
}

void WpCore::ECS::Components::CAudioSource::SetAttenuationModel(WpAudio::Settings::EAttenuationModel p_model, float p_factor)
{
	m_audioSource.SetAttenuationModel(p_model, p_factor);
}

WpAudio::Resources::Sound* WpCore::ECS::Components::CAudioSource::GetSound() const
{
	return m_sound;
}

bool WpCore::ECS::Components::CAudioSource::IsAutoplayed() const
{
	return m_autoPlay;
}

float WpCore::ECS::Components::CAudioSource::GetVolume() const
{
	return m_audioSource.GetVolume();
}

float WpCore::ECS::Components::CAudioSource::GetPan() const
{
	return m_audioSource.GetPan();
}

bool WpCore::ECS::Components::CAudioSource::IsLooped() const
{
	return m_audioSource.IsLooped();
}

float WpCore::ECS::Components::CAudioSource::GetPitch() const
{
	return m_audioSource.GetPitch();
}

bool WpCore::ECS::Components::CAudioSource::IsPlaying() const
{
	return m_audioSource.IsPlaying();
}

bool WpCore::ECS::Components::CAudioSource::IsSpatial() const
{
	return m_audioSource.IsSpatial();
}

float WpCore::ECS::Components::CAudioSource::GetAttenuationThreshold() const
{
	return m_audioSource.GetAttenuationThreshold();
}

WpAudio::Settings::EAttenuationModel WpCore::ECS::Components::CAudioSource::GetAttenuationModel() const
{
	return m_audioSource.GetAttenuationModel();
}

float WpCore::ECS::Components::CAudioSource::GetAttenuationFactor() const
{
	return m_audioSource.GetAttenuationFactor();
}

void WpCore::ECS::Components::CAudioSource::Play()
{
	if (owner.IsActive() && m_sound)
		m_audioSource.Play(*m_sound);
}

void WpCore::ECS::Components::CAudioSource::Pause()
{
	if (owner.IsActive())
		m_audioSource.Pause();
}

void WpCore::ECS::Components::CAudioSource::Resume()
{
	if (owner.IsActive())
		m_audioSource.Resume();
}

void WpCore::ECS::Components::CAudioSource::Stop()
{
	if (owner.IsActive())
		m_audioSource.Stop();
}

void WpCore::ECS::Components::CAudioSource::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	using namespace WpCore::Helpers;

	Serializer::SerializeBoolean(p_doc, p_node, "autoplay", m_autoPlay);
	Serializer::SerializeBoolean(p_doc, p_node, "spatial", IsSpatial());
	Serializer::SerializeFloat(p_doc, p_node, "volume", GetVolume());
	Serializer::SerializeFloat(p_doc, p_node, "pan", GetPan());
	Serializer::SerializeBoolean(p_doc, p_node, "looped", IsLooped());
	Serializer::SerializeFloat(p_doc, p_node, "pitch", GetPitch());
	Serializer::SerializeFloat(p_doc, p_node, "attenuation_threshold", GetAttenuationThreshold());
	Serializer::SerializeInt(p_doc, p_node, "attenuation_model", static_cast<int>(GetAttenuationModel()));
	Serializer::SerializeFloat(p_doc, p_node, "attenuation_factor", GetAttenuationFactor());
	Serializer::SerializeSound(p_doc, p_node, "audio_clip", m_sound);
}

void WpCore::ECS::Components::CAudioSource::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	using namespace WpCore::Helpers;

	Serializer::DeserializeBoolean(p_doc, p_node, "autoplay", m_autoPlay);
	SetSpatial(Serializer::DeserializeBoolean(p_doc, p_node, "spatial"));
	SetVolume(Serializer::DeserializeFloat(p_doc, p_node, "volume"));
	SetPan(Serializer::DeserializeFloat(p_doc, p_node, "pan"));
	SetLooped(Serializer::DeserializeBoolean(p_doc, p_node, "looped"));
	SetPitch(Serializer::DeserializeFloat(p_doc, p_node, "pitch"));
	SetAttenuationThreshold(Serializer::DeserializeFloat(p_doc, p_node, "attenuation_threshold"));

	// Absent in scenes saved before the attenuation model was exposed: the
	// reference overloads keep the current (exponential) defaults then.
	int attenuationModel = static_cast<int>(GetAttenuationModel());
	Serializer::DeserializeInt(p_doc, p_node, "attenuation_model", attenuationModel);
	float attenuationFactor = GetAttenuationFactor();
	Serializer::DeserializeFloat(p_doc, p_node, "attenuation_factor", attenuationFactor);
	if (attenuationModel >= static_cast<int>(WpAudio::Settings::EAttenuationModel::NONE) &&
		attenuationModel <= static_cast<int>(WpAudio::Settings::EAttenuationModel::EXPONENTIAL_DISTANCE))
	{
		SetAttenuationModel(static_cast<WpAudio::Settings::EAttenuationModel>(attenuationModel), attenuationFactor);
	}
	Serializer::DeserializeSound(p_doc, p_node, "audio_clip", m_sound);
}

void WpCore::ECS::Components::CAudioSource::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	using namespace WpAudio::Entities;
	using namespace WpCore::Helpers;

	GUIDrawer::DrawSound(p_root, "Sound", m_sound);
	GUIDrawer::DrawBoolean(p_root, "Auto-play", m_autoPlay);
	GUIDrawer::DrawScalar<float>(p_root, "Volume", std::bind(&CAudioSource::GetVolume, this), std::bind(&CAudioSource::SetVolume, this, std::placeholders::_1), 0.01f, 0.0f, 1.0f);
	GUIDrawer::DrawScalar<float>(p_root, "Pan", std::bind(&CAudioSource::GetPan, this), std::bind(&CAudioSource::SetPan, this, std::placeholders::_1), 0.01f, -1.0f, 1.0f);
	GUIDrawer::DrawBoolean(p_root, "Looped", std::bind(&CAudioSource::IsLooped, this), std::bind(&CAudioSource::SetLooped, this, std::placeholders::_1));
	GUIDrawer::DrawScalar<float>(p_root, "Pitch", std::bind(&CAudioSource::GetPitch, this), std::bind(&CAudioSource::SetPitch, this, std::placeholders::_1), 0.01f, 0.01f, 10000.0f);
	GUIDrawer::DrawBoolean(p_root, "Spatial", std::bind(&CAudioSource::IsSpatial, this), std::bind(&CAudioSource::SetSpatial, this, std::placeholders::_1));
	GUIDrawer::DrawScalar<float>(p_root, "Attenuation threshold", std::bind(&CAudioSource::GetAttenuationThreshold, this), std::bind(&CAudioSource::SetAttenuationThreshold, this, std::placeholders::_1), 0.5f);

	GUIDrawer::CreateTitle(p_root, "Attenuation model");
	auto& attenuationModel = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(static_cast<int>(GetAttenuationModel()));
	attenuationModel.choices.emplace(static_cast<int>(WpAudio::Settings::EAttenuationModel::NONE), "None");
	attenuationModel.choices.emplace(static_cast<int>(WpAudio::Settings::EAttenuationModel::INVERSE_DISTANCE), "Inverse distance");
	attenuationModel.choices.emplace(static_cast<int>(WpAudio::Settings::EAttenuationModel::LINEAR_DISTANCE), "Linear distance");
	attenuationModel.choices.emplace(static_cast<int>(WpAudio::Settings::EAttenuationModel::EXPONENTIAL_DISTANCE), "Exponential distance");
	attenuationModel.ValueChangedEvent += [this](int p_choice)
	{
		SetAttenuationModel(static_cast<WpAudio::Settings::EAttenuationModel>(p_choice), GetAttenuationFactor());
	};

	GUIDrawer::CreateTitle(p_root, "Spatial graph");
	auto& graph = p_root.CreateWidget<WpUI::Widgets::Plots::PlotLines>(std::vector<float>(), -0.1f, 1.1f);

	graph.size.y = 75.0f;

	auto& graphDispacther = graph.AddPlugin<WpUI::Plugins::DataDispatcher<std::vector<float>>>();
	graphDispacther.RegisterGatherer([this, &graph]()->std::vector<float>
	{ 
		auto lerp = [](float a, float b, float t) { return a + t * (b - a); };

		std::vector<float> result;

		WpMaths::FVector3 listenerPosition(0.0f, 0.0f, 0.0f);
		bool playMode = WpCore::Global::ServiceLocator::Get<SceneSystem::SceneManager>().GetCurrentScene()->IsPlaying();
		auto mainListener = WpCore::Global::ServiceLocator::Get<WpAudio::Core::AudioEngine>().FindMainListener(!playMode);
		if (mainListener)
		{
			listenerPosition = mainListener->GetTransform().GetWorldPosition();
		}

		float distanceToListener = WpMaths::FVector3::Distance(listenerPosition, owner.transform.GetWorldPosition());

		for (float graphX = 0.0f; graphX < 50.0f; graphX += 0.25f)
		{
			float graphY = graphX < m_audioSource.GetAttenuationThreshold() ? 1.0f : 1.0f / (1.0f + 1.0f * (graphX - m_audioSource.GetAttenuationThreshold()));

			if (std::abs(graphX - distanceToListener) <= 0.25f)
			{
				graph.forceHover = static_cast<int>(graphX * 4.0f);
				graph.overlay = std::to_string(static_cast<int>(graphY * 100.0f)) + "%";
			}

			result.push_back(graphY);
		}

		return result;
	});
}

void WpCore::ECS::Components::CAudioSource::OnUpdate(float p_deltaTime)
{
	const auto position = owner.transform.GetWorldPosition();

	// Derive the world-space velocity from the frame-to-frame delta so the
	// audio backend can apply the Doppler effect to spatialized sounds.
	if (m_hasPreviousPosition && p_deltaTime > 0.0f)
	{
		auto velocity = (position - m_previousPosition) / p_deltaTime;

		// Guard against teleports/hierarchy jumps producing huge spikes.
		const float speed = WpMaths::FVector3::Length(velocity);
		if (speed > 100.0f)
			velocity = velocity * (100.0f / speed);

		m_audioSource.SetVelocity(velocity);
	}

	m_previousPosition = position;
	m_hasPreviousPosition = true;
}

void WpCore::ECS::Components::CAudioSource::OnEnable()
{
	if (m_autoPlay)
		Play();
}

void WpCore::ECS::Components::CAudioSource::OnDisable()
{
	m_audioSource.Stop();
}
