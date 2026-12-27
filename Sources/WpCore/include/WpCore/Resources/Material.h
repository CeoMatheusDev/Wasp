/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <map>

#include <WpCore/API/ISerializable.h>
#include <WpRendering/Data/Material.h>

namespace WpCore::Resources
{
	/**
	* Engine material, which inherits from WpRendering Material and adds serialization capabilities
	*/
	class Material : public WpRendering::Data::Material, public API::ISerializable
	{
	public:
		/**
		* Serialize the material
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the material
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		const std::string path;
	};
}
