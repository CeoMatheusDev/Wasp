project "WpGame"
	language "C++"
	cppdialect "C++20"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	debugdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	fatalwarnings { "All" }
	
	files {
		"**.h",
		"**.inl",
		"**.cpp",
		"**.lua",
		"**.ini",
	}

	includedirs {
		-- Dependencies
		dependdir .. "Vulkan-Headers-1.4.372/include",
		dependdir .. "SDL3-3.2.30/include",
		dependdir .. "glslang-16.7.0",
		premakedir .. "glslang/include",
		dependdir .. "ImGui-1.92.7/include",
		dependdir .. "tracy-0.11.1",
		dependdir .. "PhysX-5.9.1/include",
		dependdir .. "PhysX-5.9.1/source/common/include",

		-- WaspEngine SDK
		"%{wks.location}/Sources/WpAudio/include",
		"%{wks.location}/Sources/WpCore/include",
		"%{wks.location}/Sources/WpDebug/include",
		"%{wks.location}/Sources/WpMaths/include",
		"%{wks.location}/Sources/WpPhysics/include",
		"%{wks.location}/Sources/WpRendering/include",
		"%{wks.location}/Sources/WpTools/include",
		"%{wks.location}/Sources/WpUI/include",
		"%{wks.location}/Sources/WpWindowing/include",

		-- Current project
		"include"
	}

	filter { "system:windows" }
		includedirs { premakedir .. "SDL3/windows" }
	filter { "system:linux" }
		includedirs { premakedir .. "SDL3/linux" }
	filter {}

	links {
		-- Dependencies
		"assimp",
		"PhysX",
		"freetype",
		"SDL3",
		"VulkanLoader",
		"glslang",
		"ImGui",
		"lua",
		"soloud",
		"tinyxml2",
		"tracy",

		-- WaspEngine SDK
		"WpAudio",
		"WpCore",
		"WpDebug",
		"WpMaths",
		"WpPhysics",
		"WpRendering",
		"WpTools",
		"WpUI",
		"WpWindowing"
    }

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"
		kind "ConsoleApp"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "Speed"
		kind "WindowedApp"

	filter { "system:windows" }
		-- forces post-build commands to trigger even if nothing changed
		fastuptodate "Off"

		files {
			"**.rc",
		}

		links {
			-- Precompiled Libraries
			"dbghelp.lib",
		}

		postbuildcommands {
			"for /f \"delims=|\" %%i in ('dir /B /S \"%{dependdir}\\*.dll\"') do xcopy /Q /Y \"%%i\" \"%{outputdir}%{cfg.buildcfg}\\%{prj.name}\"",
			"xcopy /Y /I /Q \"%{outputdir}%{cfg.buildcfg}\\VulkanLoader\\vulkan-1.dll\" \"%{outputdir}%{cfg.buildcfg}\\%{prj.name}\\\"",
			"xcopy \"%{resdir}Engine\\*\" \"%{outputdir}%{cfg.buildcfg}\\%{prj.name}\\Data\\Engine\" /y /i /r /e /q",
			"EXIT /B 0"
		}

	filter { "system:linux" }
		links {
			"dl",
			"pthread",
		}

		-- Force inclusion of all symbols from these libraries
		linkoptions {
			"-Wl,--whole-archive",
			outputdir .. "%{cfg.buildcfg}/SDL3/libSDL3.a",
			outputdir .. "%{cfg.buildcfg}/glslang/libglslang.a",
			outputdir .. "%{cfg.buildcfg}/ImGui/libImGui.a",
			outputdir .. "%{cfg.buildcfg}/PhysX/libPhysX.a",
			outputdir .. "%{cfg.buildcfg}/lua/liblua.a",
			outputdir .. "%{cfg.buildcfg}/soloud/libsoloud.a",
			outputdir .. "%{cfg.buildcfg}/WpAudio/libWpAudio.a",
			outputdir .. "%{cfg.buildcfg}/assimp/libassimp.a",
			outputdir .. "%{cfg.buildcfg}/tinyxml2/libtinyxml2.a",
			"-Wl,--no-whole-archive",
			"-Wl,--allow-multiple-definition",  -- Tracy and PhysX have some duplicate symbols
			"-Wl,-rpath,'$$ORIGIN'",
		}

		postbuildcommands {
			"mkdir -p %{outputdir}%{cfg.buildcfg}/%{prj.name}/Data",
			"cp -r %{resdir}Engine %{outputdir}%{cfg.buildcfg}/%{prj.name}/Data/Engine",
			"cp %{outputdir}%{cfg.buildcfg}/VulkanLoader/libvulkan.so.1 %{outputdir}%{cfg.buildcfg}/%{prj.name}/",
			"true"
		}

