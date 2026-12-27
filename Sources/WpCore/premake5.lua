project "WpCore"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	fatalwarnings { "All" }

	-- If MSVC, set big obj flag
	filter { "toolset:msc" }
		buildoptions { "/bigobj" }
	filter {}

	files {
		"**.h",
		"**.inl",
		"**.cpp",
		"**.lua",
		"**.ini"
	}

	includedirs {
		-- Dependencies
		dependdir .. "Vulkan-Headers-1.4.372/include",
		dependdir .. "SDL3-3.2.30/include",
		dependdir .. "glslang-16.7.0",
		premakedir .. "glslang/include",
		dependdir .. "ImGui-1.92.7/include",
		dependdir .. "lua-5.4.7/include",
		dependdir .. "sol-3.5.0/include",
		dependdir .. "tinyxml2-7.0.1/include",
		dependdir .. "tracy-0.11.1",
		dependdir .. "PhysX-5.9.1/include",
		dependdir .. "PhysX-5.9.1/source/common/include",

		-- WaspEngine SDK
		"%{wks.location}/Sources/WpAudio/include",
		"%{wks.location}/Sources/WpDebug/include",
		"%{wks.location}/Sources/WpMaths/include",
		"%{wks.location}/Sources/WpPhysics/include",
		"%{wks.location}/Sources/WpRendering/include",
		"%{wks.location}/Sources/WpTools/include",
		"%{wks.location}/Sources/WpUI/include",
		"%{wks.location}/Sources/WpWindowing/include",

		-- Current project
		"include",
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
