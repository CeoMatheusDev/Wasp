-- Function to read the version number from VERSION.txt
local function readVersion()
	local versionFile = io.open("VERSION.txt", "r")
	if versionFile then
		local version = versionFile:read("*l")
		versionFile:close()
		return version
	else
		error("Could not open VERSION.txt")
	end
end

local version = readVersion()

workspace "WaspEngine"
	configurations { "Debug", "Release", "Publish" }
	platforms { "x64" }
	startproject "WpEditor"
	defines {
		"LUA_SCRIPTING",
		"WASPENGINE_VERSION=\"" .. version .. "\"",
		"SOL_NO_LUA_HPP"
	}

	filter {"configurations:Debug or configurations:Release"}
		defines {
			"TRACY_ENABLE",
			"TRACY_ON_DEMAND",
			"TRACY_MEMORY_ENABLE",
		}
	filter{}

	-- Set toolset based on operating system
	filter {"system:windows"}
		toolset("msc")
		buildoptions { "/FS" } -- Prevent C1041 PDB write conflicts with parallel compilation
	filter {"system:linux"}
		toolset("clang") -- Use Clang on Linux (sol2 doesn't work well with GCC)
	filter {}

	-- Disable "Hot Reload": Doesn't work with Tracy.
	editandcontinue "Off"

outputdir = "%{wks.location}/Bin/"
objoutdir = "%{wks.location}/Bin-Int/"
dependdir = "%{wks.location}/Dependencies/"
premakedir = "%{wks.location}/premake/"
builddir = "%{wks.location}/Build/"
resdir = "%{wks.location}/Resources/"

group "Dependencies"
	include "Dependencies/ImGui-1.92.7"
	include "Dependencies/tinyxml2-7.0.1"
	include "Dependencies/tracy-0.11.1"
	include "Dependencies/lua-5.4.7"
	include "Dependencies/freetype-2.14.3"
	include "Dependencies/soloud-2020.02"
	include "Dependencies/assimp-6.0.4"
	include "premake/SDL3"
	include "premake/VulkanLoader"
	include "premake/glslang"
	include "premake/PhysX"
group ""

group "Dependencies/Prebuilt"
	include "Dependencies/stb_image-2.26"
	include "Dependencies/sol-3.5.0"
group ""

group "WaspEngine SDK"
	include "Sources/WpAudio"
	include "Sources/WpCore"
	include "Sources/WpDebug"
	include "Sources/WpMaths"
	include "Sources/WpPhysics"
	include "Sources/WpRendering"
	include "Sources/WpTools"
	include "Sources/WpUI"
	include "Sources/WpWindowing"
group ""

group "Wasp Apps"
	include "Sources/WpEditor"
	include "Sources/WpGame"
group ""

include "Resources"
