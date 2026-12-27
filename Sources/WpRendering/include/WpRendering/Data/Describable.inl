/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpDebug/Assertion.h>
#include <WpRendering/Data/Describable.h>

namespace WpRendering::Data
{
	template<typename T>
	inline void Describable::AddDescriptor(T&& p_descriptor)
	{
		WPASSERT(!HasDescriptor<T>(), "Descriptor already added");
		m_descriptors.emplace(typeid(T), std::move(p_descriptor));
	}

	template<typename T>
	inline void Describable::SetDescriptor(T&& p_descriptor)
	{
		m_descriptors.insert_or_assign(typeid(T), std::move(p_descriptor));
	}

	template<typename T>
	inline void Describable::RemoveDescriptor()
	{
		WPASSERT(HasDescriptor<T>(), "Descriptor doesn't exist.");
		if (auto it = m_descriptors.find(typeid(T)); it != m_descriptors.end())
		{
			m_descriptors.erase(it);
		}
	}

	template<typename T>
	inline bool Describable::HasDescriptor() const
	{
		return m_descriptors.contains(typeid(T));
	}

	template<typename T>
	inline const T& Describable::GetDescriptor() const
	{
		auto it = m_descriptors.find(typeid(T));
		WPASSERT(it != m_descriptors.end(), "Couldn't find a descriptor matching the given type T.");
		return std::any_cast<const T&>(it->second);
	}

	template<typename T>
	inline bool Describable::TryGetDescriptor(WpTools::Utils::OptRef<const T>& p_outDescriptor) const
	{
		if (auto it = m_descriptors.find(typeid(T)); it != m_descriptors.end())
		{
			p_outDescriptor = std::any_cast<const T&>(it->second);
			return true;
		}

		return false;
	}
}
