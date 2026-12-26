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
		dependdir .. "Vulkan-Headers/include",
		dependdir .. "SDL3/include",
		dependdir .. "glslang",
		premakedir .. "glslang/include",
		dependdir .. "ImGui/include",
		dependdir .. "lua/include",
		dependdir .. "sol/include",
		dependdir .. "tinyxml2/include",
		dependdir .. "tracy",
		dependdir .. "PhysX/physx/include",
		dependdir .. "PhysX/physx/source/common/include",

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
