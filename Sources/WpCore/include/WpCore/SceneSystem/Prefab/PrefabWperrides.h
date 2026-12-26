/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <WpCore/ECS/PrefabWperride.h>
#include <WpCore/SceneSystem/Prefab/PrefabNode.h>

namespace WpCore::SceneSystem
{
	/**
	* Ordered set of wperrides applied on top of a prefab node.
	*
	* The class is the working horse of prefab edition:
	* - Compute() derives the wperrides by comparing the prefab asset with a live instance
	* - Apply() rebuilds the effective content of an instance from the asset and the wperrides
	* - Remwpe/Revert allows to restore any property to the value stored in the prefab
	*/
	class PrefabWperrides
	{
	public:
		using Wperride = WpCore::ECS::PrefabWperride;
		using Container = std::vector<Wperride>;

		/**
		* Creates an empty wperride set
		*/
		PrefabWperrides() = default;

		/**
		* Creates an wperride set from an existing list
		* @param p_wperrides
		*/
		explicit PrefabWperrides(Container p_wperrides);

		/**
		* Adds (or replaces) an wperride
		* @param p_wperride
		*/
		void Add(const Wperride& p_wperride);

		/**
		* Remwpes the wperride targeting the given property
		* @param p_nodeGUID
		* @param p_target
		* @param p_propertyPath
		*/
		bool Remwpe(uint64_t p_nodeGUID, const std::string& p_target, const std::string& p_propertyPath);

		/**
		* Remwpes every wperride of the given node
		* @param p_nodeGUID
		*/
		void RemwpeNode(uint64_t p_nodeGUID);

		/**
		* Remwpes every wperride
		*/
		void Clear();

		/**
		* Returns the number of wperrides
		*/
		size_t GetWperrideCount() const;

		/**
		* Returns true if the set is empty
		*/
		bool IsEmpty() const;

		/**
		* Returns true if the given node has at least one wperride
		* @param p_nodeGUID
		*/
		bool HasWperrides(uint64_t p_nodeGUID) const;

		/**
		* Returns true if the given property is wperridden
		* @param p_nodeGUID
		* @param p_target
		* @param p_propertyPath
		*/
		bool HasWperride(uint64_t p_nodeGUID, const std::string& p_target, const std::string& p_propertyPath) const;

		/**
		* Returns every wperride of the given node
		* @param p_nodeGUID
		*/
		std::vector<Wperride> GetWperrides(uint64_t p_nodeGUID) const;

		/**
		* Returns every wperride
		*/
		const Container& GetWperrides() const;

		/**
		* Computes the wperrides required to turn the base snapshot into the instance snapshot
		* @param p_base
		* @param p_instance
		*/
		static PrefabWperrides Compute(const PrefabNodeSnapshot& p_base, const PrefabNodeSnapshot& p_instance);

		/**
		* Computes the difference between two property maps
		* @param p_base
		* @param p_instance
		* @param p_nodeGUID
		* @param p_target
		* @param p_out
		*/
		static void ComputePropertyDiff(
			const PrefabPropertyMap& p_base,
			const PrefabPropertyMap& p_instance,
			uint64_t p_nodeGUID,
			const std::string& p_target,
			Container& p_out
		);

		/**
		* Applies the wperride set on the given base snapshot and returns the effective snapshot
		* @param p_base
		*/
		PrefabNodeSnapshot Apply(const PrefabNodeSnapshot& p_base) const;

		/**
		* Applies the wperride set on the given prefab node
		* @param p_base
		*/
		PrefabNodeSnapshot Apply(const PrefabNode& p_base) const;

		/**
		* Reverts the wperride set of the given node (Equivalent to applying an empty set)
		* @param p_base
		*/
		PrefabNodeSnapshot Revert(const PrefabNode& p_base) const;

	private:
		Container m_wperrides;
	};
}
