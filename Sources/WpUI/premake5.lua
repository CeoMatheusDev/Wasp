project "WpUI"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	fatalwarnings { "All" }

	files {
		"**.h",
		"**.inl",
		"**.cpp",
		"**.lua",
		"**.ini"
	}

	includedirs {
		-- Dependencies
		dependdir .. "ImGui-1.92.7/include",
		dependdir .. "Vulkan-Headers-1.4.372/include",
		dependdir .. "SDL3-3.2.30/include",

		-- WaspEngine SDK
		"%{wks.location}/Sources/WpRendering/include",
		"%{wks.location}/Sources/WpMaths/include",
		"%{wks.location}/Sources/WpTools/include",
		"%{wks.location}/Sources/WpDebug/include",
		"%{wks.location}/Sources/WpWindowing/include",

		-- Current Project
		"include"
	}

	filter { "system:windows" }
		includedirs { premakedir .. "SDL3/windows" }
	filter { "system:linux" }
		includedirs { premakedir .. "SDL3/linux" }
	filter {}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
