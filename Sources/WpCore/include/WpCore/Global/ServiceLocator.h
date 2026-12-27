/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <cstddef>
#include <unordered_map>



#define WPSERVICE(Type) WpCore::Global::ServiceLocator::Get<Type>()

namespace WpCore::Global
{
	/**
	* Provide a way to access to core services
	*/
	class ServiceLocator
	{
	public:
		/**
		* Register a service in the service locator
		* @param p_service
		*/
		template<typename T>
		static void Provide(T& p_service)
		{
			__SERVICES[typeid(T).hash_code()] = std::any(&p_service);
		}
		
		/**
		* Returns a service of the given type (Make sure that your provided the service before calling this method)
		*/
		template<typename T>
		static T& Get()
		{
			return *std::any_cast<T*>(__SERVICES[typeid(T).hash_code()]);
		}

		/**
		* Returns true if a service of the given type has been provided
		*/
		template<typename T>
		static bool Has()
		{
			const auto found = __SERVICES.find(typeid(T).hash_code());

			return found != __SERVICES.end() && found->second.has_value();
		}

		/**
		* Returns a service of the given type, or nullptr if it has not been provided
		*/
		template<typename T>
		static T* TryGet()
		{
			const auto found = __SERVICES.find(typeid(T).hash_code());

			if (found == __SERVICES.end() || !found->second.has_value())
			{
				return nullptr;
			}

			return std::any_cast<T*>(found->second);
		}

		/**
		* Remove a previously provided service (Does nothing when the service is unknown)
		*/
		template<typename T>
		static void Revoke()
		{
			__SERVICES.erase(typeid(T).hash_code());
		}

	private:
		static std::unordered_map<std::size_t, std::any> __SERVICES;
	};
}