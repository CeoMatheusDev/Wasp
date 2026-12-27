project "ImGui"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	files {
		"**.h",
		"**.cpp",
		"**.lua"
	}

	includedirs {
		-- Dependencies
		dependdir .. "freetype-2.14.3/include",
		dependdir .. "SDL3-3.2.30/include",
		dependdir .. "Vulkan-Headers-1.4.372/include",

		-- Current Project
		"include"
	}

filter { "system:windows" }
	includedirs { premakedir .. "SDL3/windows" }
filter { "system:linux" }
	includedirs { premakedir .. "SDL3/linux" }
filter {}

	defines { "IMGUI_ENABLE_FREETYPE" }

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
