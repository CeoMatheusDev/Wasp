/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpRendering/Utils/ShaderUtil.h>

namespace WpRendering::Utils
{
	std::string GetShaderTypeName(Types::EShaderType p_type)
	{
		switch (p_type)
		{
			case Types::EShaderType::VERTEX: return "Vertex";
			case Types::EShaderType::FRAGMENT: return "Fragment";
			default: return "None";
		}
	}
}
