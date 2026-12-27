project "WpRendering"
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
		dependdir .. "assimp-6.0.4/include",
		dependdir .. "Vulkan-Headers-1.4.372/include",
		dependdir .. "SDL3-3.2.30/include",
		dependdir .. "glslang-16.7.0",
		premakedir .. "glslang/include",
		dependdir .. "stb_image-2.26/include",
		dependdir .. "tracy-0.11.1",

		-- WaspEngine SDK
		"%{wks.location}/Sources/WpWindowing/include",
		"%{wks.location}/Sources/WpDebug/include",
		"%{wks.location}/Sources/WpMaths/include",
		"%{wks.location}/Sources/WpTools/include",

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
