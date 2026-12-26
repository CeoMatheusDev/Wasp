/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace tinyxml2
{
	class XMLDocument;
	class XMLNode;
}

namespace WpCore::ECS
{
	/**
	* Defines how an wperride alters the prefab value it targets.
	*/
	enum class EPrefabWperrideType : int
	{
		MODIFIED = 0,
		ADDED,
		REMWPED
	};

	/**
	* A single modification applied to a prefab instance.
	*
	* Wperrides are stored on the instance (in the scene file), which allows a prefab asset
	* to evolve without destroying the tweaks made on its instances: applying prefab changes
	* only updates the properties that are not wperridden.
	*/
	struct PrefabWperride
	{
		/** GUID of the prefab node the wperride applies to */
		uint64_t nodeGUID = 0;

		/** Target of the wperride: "" for the actor itself, "C:Type" for a component, "B:Name" for a behaviour */
		std::string target;

		/** Property path inside the target (Empty when the whole target is added or remwped) */
		std::string propertyPath;

		/** Serialized value of the property */
		std::string value;

		/** How the wperride alters the prefab */
		EPrefabWperrideType type = EPrefabWperrideType::MODIFIED;
	};

	/**
	* Returns the canonical name of an wperride type
	* @param p_type
	*/
	std::string_view GetPrefabWperrideTypeName(EPrefabWperrideType p_type);

	/**
	* Returns the wperride type matching the given canonical name
	* @param p_name
	*/
	EPrefabWperrideType GetPrefabWperrideTypeFromName(std::string_view p_name);

	/**
	* Returns true if two wperrides target the same property
	* @param p_lhs
	* @param p_rhs
	*/
	bool TargetsSameProperty(const PrefabWperride& p_lhs, const PrefabWperride& p_rhs);

	/**
	* Writes the given wperrides inside a <prefab_wperrides> node attached to the given parent
	* @param p_wperrides
	* @param p_doc
	* @param p_parent
	* @param p_force (Always write the node, even when there is no wperride. Used to mark instances as wperride-aware)
	*/
	void SerializePrefabWperrides(
		const std::vector<PrefabWperride>& p_wperrides,
		tinyxml2::XMLDocument& p_doc,
		tinyxml2::XMLNode& p_parent,
		bool p_force = false
	);

	/**
	* Reads the wperrides stored in the <prefab_wperrides> node of the given parent
	* @param p_parent
	* @param p_wasPresent (Optional: set to true when the node exists, even if it holds no wperride)
	*/
	std::vector<PrefabWperride> DeserializePrefabWperrides(const tinyxml2::XMLNode& p_parent, bool* p_wasPresent = nullptr);
}
