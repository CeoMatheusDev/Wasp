-- glslang (GLSL -> SPIR-V compiler) built from the Dependencies/glslang
-- submodule. WaspEngine compiles its .wpfx shaders to SPIR-V at runtime with
-- this library, so no external shader compiler needs to be installed.
-- The SPIR-V optimizer (SPIRV-Tools) is disabled (ENABLE_OPT=0), which drops
-- the SpvTools.cpp translation unit from the build.

project "glslang"
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	-- @note ENABLE_HLSL must NOT be defined at all (glslang guards HLSL code
	-- with #ifdef ENABLE_HLSL; defining it, even to 0, pulls in HLSL symbols
	-- that no longer exist in this glslang version). Omitting it disables HLSL.
	defines {
		"ENABLE_OPT=0",
	}

	files {
		dependdir .. "glslang-16.7.0/glslang/GenericCodeGen/*.cpp",
		dependdir .. "glslang-16.7.0/glslang/MachineIndependent/*.cpp",
		dependdir .. "glslang-16.7.0/glslang/MachineIndependent/preprocessor/*.cpp",
		dependdir .. "glslang-16.7.0/glslang/ResourceLimits/*.cpp",
		dependdir .. "glslang-16.7.0/glslang/OSDependent/Unix/*.cpp",
		dependdir .. "glslang-16.7.0/glslang/OSDependent/Windows/*.cpp",
		dependdir .. "glslang-16.7.0/SPIRV/*.cpp",
		-- headers (for the IDE / project generation only)
		dependdir .. "glslang-16.7.0/glslang/**/*.h",
		dependdir .. "glslang-16.7.0/SPIRV/*.h",
		dependdir .. "glslang-16.7.0/glslang/OSDependent/Unix/*.h",
		dependdir .. "glslang-16.7.0/glslang/OSDependent/Windows/*.h",
	}

	removefiles {
		dependdir .. "glslang-16.7.0/SPIRV/SpvTools.cpp", -- requires SPIRV-Tools (ENABLE_OPT=0)
	}

	filter { "system:windows" }
		removefiles { dependdir .. "glslang-16.7.0/glslang/OSDependent/Unix/*.cpp" }
	filter {}

	filter { "system:linux" }
		removefiles { dependdir .. "glslang-16.7.0/glslang/OSDependent/Windows/*.cpp" }
	filter {}

	includedirs {
		dependdir .. "glslang-16.7.0",
		premakedir .. "glslang/include", -- generated glslang/build_info.h (CMake normally creates it)
	}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
