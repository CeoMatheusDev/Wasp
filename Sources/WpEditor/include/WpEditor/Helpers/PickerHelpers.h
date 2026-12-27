/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <string>

#include <WpCore/Helpers/GUIHelpers.h>
#include <WpTools/Utils/PathParser.h>

namespace WpEditor::Helpers::PickerHelpers
{
	/**
	* Scan the project and/or engine asset directories for files of the given type
	* and append a PickerItem for each one to p_list.
	* Items whose key (resource path) is already present in the list are skipped.
	*
	* @param p_list             Target list to append to
	* @param p_fileType         File type filter (UNKNOWN = all known types)
	* @param p_onSelected       Called with the resource path when the item is selected
	* @param p_searchProject    Include project assets
	* @param p_searchEngine     Include engine assets
	* @param p_filter           Optional predicate; return false to exclude an item (receives resource path)
	*/
	void AddFileItems(
		WpCore::Helpers::GUIHelpers::PickerItemList& p_list,
		WpTools::Utils::PathParser::EFileType p_fileType,
		std::function<void(std::string)> p_onSelected,
		bool p_searchProject = true,
		bool p_searchEngine = true,
		std::function<bool(const std::string&)> p_filter = {}
	);
}
