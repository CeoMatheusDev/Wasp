/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <WpTools/Utils/PathParser.h>

std::string WpTools::Utils::PathParser::MakeWindowsStyle(const std::string & p_path)
{
	std::string result;
	result.resize(p_path.size());

	for (size_t i = 0; i < p_path.size(); ++i)
		result[i] = p_path[i] == '/' ? '\\' : p_path[i];

	return result;
}

std::string WpTools::Utils::PathParser::MakeNonWindowsStyle(const std::string & p_path)
{
	std::string result;
	result.resize(p_path.size());

	for (size_t i = 0; i < p_path.size(); ++i)
		result[i] = p_path[i] == '\\' ? '/' : p_path[i];

	return result;
}

std::string WpTools::Utils::PathParser::GetFriendlyPath(const std::string& p_path)
{
	const std::string normalized = MakeNonWindowsStyle(p_path);

	if (!normalized.empty() && normalized[0] == ':')
		return "{ENGINE}/" + normalized.substr(1);

	return normalized;
}

std::string WpTools::Utils::PathParser::GetContainingFolder(const std::string & p_path)
{
	std::string result;

	bool extraction = false;

	for (auto it = p_path.rbegin(); it != p_path.rend(); ++it)
	{
		if (extraction)
			result += *it;

		if (!extraction && it != p_path.rbegin() && (*it == '\\' || *it == '/'))
			extraction = true;
	}

	std::reverse(result.begin(), result.end());

	if (!result.empty() && result.back() != '\\')
		result += '\\';

	return result;
}

std::string WpTools::Utils::PathParser::GetElementName(const std::string & p_path)
{
	std::string result;

	std::string path = p_path;
	if (!path.empty() && path.back() == '\\')
		path.pop_back();

	for (auto it = path.rbegin(); it != path.rend() && *it != '\\' && *it != '/'; ++it)
		result += *it;

	std::reverse(result.begin(), result.end());

	return result;
}

std::string WpTools::Utils::PathParser::GetExtension(const std::string & p_path)
{
	std::string result;

	for (auto it = p_path.rbegin(); it != p_path.rend() && *it != '.'; ++it)
		result += *it;

	std::reverse(result.begin(), result.end());

	return result;
}

std::string WpTools::Utils::PathParser::FileTypeToString(EFileType p_fileType)
{
	switch (p_fileType)
	{
	case WpTools::Utils::PathParser::EFileType::MODEL:		return "Model";
	case WpTools::Utils::PathParser::EFileType::TEXTURE:	return "Texture";
	case WpTools::Utils::PathParser::EFileType::SHADER:		return "Shader";
	case WpTools::Utils::PathParser::EFileType::SHADER_PART:return "Shader_Part";
	case WpTools::Utils::PathParser::EFileType::MATERIAL:	return "Material";
	case WpTools::Utils::PathParser::EFileType::SOUND:		return "Sound";
	case WpTools::Utils::PathParser::EFileType::SCENE:		return "Scene";
	case WpTools::Utils::PathParser::EFileType::PREFAB:	return "Prefab";
	case WpTools::Utils::PathParser::EFileType::SCRIPT:		return "Script";
	case WpTools::Utils::PathParser::EFileType::FONT:		return "Font";
	default:												return "Unknown";
	}
}

WpTools::Utils::PathParser::EFileType WpTools::Utils::PathParser::StringToFileType(const std::string& p_type)
{
	if (p_type == "Model")    return EFileType::MODEL;
	if (p_type == "Texture")  return EFileType::TEXTURE;
	if (p_type == "Shader")   return EFileType::SHADER;
	if (p_type == "Material") return EFileType::MATERIAL;
	if (p_type == "Sound")    return EFileType::SOUND;
	if (p_type == "Prefab")   return EFileType::PREFAB;
	return EFileType::UNKNOWN;
}

WpTools::Utils::PathParser::EFileType WpTools::Utils::PathParser::GetFileType(const std::string & p_path)
{
	std::string ext = GetExtension(p_path);
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	if (ext == "fbx" || ext == "obj" || ext == "glb" || ext == "gltf" || ext == "vrm") return EFileType::MODEL;
	else if (ext == "png" || ext == "jpeg" || ext == "jpg" || ext == "tga" || ext == "hdr") return EFileType::TEXTURE;
	else if (ext == "wpfx") return EFileType::SHADER;
	else if (ext == "wpfxh") return EFileType::SHADER_PART;
	else if (ext == "wpmat") return EFileType::MATERIAL;
	else if (ext == "wav" || ext == "mp3" || ext == "ogg") return EFileType::SOUND;
	else if (ext == "wpscene") return EFileType::SCENE;
	else if (ext == "wpprefab") return EFileType::PREFAB;
	else if (ext == "lua" || ext == "ovscript") return EFileType::SCRIPT;
	else if (ext == "ttf") return EFileType::FONT;

	return EFileType::UNKNOWN;
}

std::filesystem::path WpTools::Utils::PathParser::GetRealPath(
	const std::filesystem::path& p_path,
	const std::filesystem::path& p_enginePath,
	const std::filesystem::path& p_projectPath
)
{
	const std::string normalizedPath = MakeNonWindowsStyle(p_path.string());

	if (!normalizedPath.empty() && normalizedPath[0] == ':')
	{
		return (p_enginePath / normalizedPath.substr(1)).lexically_normal();
	}

	return (p_projectPath / normalizedPath).lexically_normal();
}
