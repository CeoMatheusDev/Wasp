project "WpWindowing"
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
		dependdir .. "SDL3-3.2.30/include",

		-- WaspEngine SDK
		"%{wks.location}/Sources/WpRendering/include",
		"%{wks.location}/Sources/WpTools/include",

		-- Current Project
		"include"
	}

	links {
		"WpTools"
	}

	filter { "system:windows" }
		includedirs { premakedir .. "SDL3/windows" }
	filter { "system:linux" }
		includedirs { premakedir .. "SDL3/linux" }
	filter {}

	filter { "system:windows" }
		characterset ("MBCS")

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
