project "WpEditor"
	language "C++"
	cppdialect "C++20"
	targetname "Wasp"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	debugdir "%{wks.location}/Build/%{cfg.buildcfg}"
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
		dependdir .. "tinyxml2-7.0.1/include",
		dependdir .. "PhysX-5.9.1/include",
		dependdir .. "PhysX-5.9.1/source/common/include",
		dependdir .. "tracy-0.11.1",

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
		-- Dependencies (order matters on Linux!)
		"PhysX",
		"freetype",
		"ImGui",
		"lua",
		"soloud",
		"tinyxml2",
		"tracy",

		-- WaspEngine SDK
		"WpAudio",
		"WpCore",
		"WpDebug",
		"WpGame", -- Necessary to be built before the editor to allow building
		"WpMaths",
		"WpPhysics",
		"WpRendering",
		"WpTools",
		"WpUI",
		"WpWindowing",

		-- Dependencies that others depend on - must come after
		"assimp",
		"SDL3",
		"VulkanLoader",
		"glslang",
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
		characterset ("MBCS")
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

			"rmdir /s /q \"%{builddir}%{cfg.buildcfg}\\Data\"",

			"xcopy \"%{resdir}Engine\\*\" \"%{builddir}%{cfg.buildcfg}\\Data\\Engine\" /y /i /r /e /q",
			"xcopy \"%{resdir}Editor\\*\" \"%{builddir}%{cfg.buildcfg}\\Data\\Editor\" /y /i /r /e /q",
			"xcopy \"%{prj.location}\\layout.ini\" \"%{builddir}%{cfg.buildcfg}\\Config\\\" /y /i",

			"xcopy \"%{wks.location}\\Tools\\tracy-profiler.exe\" \"%{builddir}%{cfg.buildcfg}\\Tools\\\" /y /i",

			"xcopy /Y /I /Q /D \"%{outputdir}%{cfg.buildcfg}\\%{prj.name}\\*.exe\" \"%{builddir}%{cfg.buildcfg}\\\"",
			"xcopy /Y /I /Q /D \"%{outputdir}%{cfg.buildcfg}\\%{prj.name}\\*.dll\" \"%{builddir}%{cfg.buildcfg}\\\"",

			"xcopy \"%{outputdir}Debug\\WpGame\\*.exe\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Debug\" /y /i /c",
			"xcopy \"%{outputdir}Debug\\WpGame\\*.dll\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Debug\" /y /i /c",
			"xcopy \"%{outputdir}Release\\WpGame\\*.exe\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Release\" /y /i /c",
			"xcopy \"%{outputdir}Release\\WpGame\\*.dll\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Release\" /y /i /c",
			"xcopy \"%{outputdir}Publish\\WpGame\\*.exe\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Publish\" /y /i /c",
			"xcopy \"%{outputdir}Publish\\WpGame\\*.dll\" \"%{builddir}%{cfg.buildcfg}\\Builder\\Publish\" /y /i /c",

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
			-- Export the engine symbols so plugin libraries resolve them when they are loaded
			"-rdynamic",
		}

		postbuildcommands {
			"rm -rf %{builddir}%{cfg.buildcfg}/Data",
			"mkdir -p %{builddir}%{cfg.buildcfg}/Data",
			"mkdir -p %{builddir}%{cfg.buildcfg}/Config",
			"mkdir -p %{builddir}%{cfg.buildcfg}/Builder/Debug",
			"mkdir -p %{builddir}%{cfg.buildcfg}/Builder/Release",
			"mkdir -p %{builddir}%{cfg.buildcfg}/Builder/Publish",

			"cp -r %{resdir}Engine %{builddir}%{cfg.buildcfg}/Data/Engine",
			"cp -r %{resdir}Editor %{builddir}%{cfg.buildcfg}/Data/Editor",
			"cp %{prj.location}/layout.ini %{builddir}%{cfg.buildcfg}/Config/ 2>/dev/null || true",

			"cp %{outputdir}%{cfg.buildcfg}/VulkanLoader/libvulkan.so.1 %{outputdir}%{cfg.buildcfg}/%{prj.name}/",
			"cp %{outputdir}%{cfg.buildcfg}/%{prj.name}/Wasp %{builddir}%{cfg.buildcfg}/",
			"cp %{outputdir}%{cfg.buildcfg}/VulkanLoader/libvulkan.so.1 %{builddir}%{cfg.buildcfg}/",

			"cp %{outputdir}%{cfg.buildcfg}/WpGame/WpGame %{builddir}%{cfg.buildcfg}/Builder/%{cfg.buildcfg}/WpGame",
			"cp %{outputdir}%{cfg.buildcfg}/VulkanLoader/libvulkan.so.1 %{builddir}%{cfg.buildcfg}/Builder/%{cfg.buildcfg}/",

			"true"
		}
