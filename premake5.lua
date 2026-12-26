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

	filter {"system:windows"}
		toolset("msc")
		buildoptions { "/FS" }
	filter {"system:linux"}
		toolset("clang")
	filter {}

	editandcontinue "Off"

outputdir = "%{wks.location}/Bin/"
objoutdir = "%{wks.location}/Bin-Int/"
dependdir = "%{wks.location}/Dependencies/"
builddir = "%{wks.location}/Build/"
resdir = "%{wks.location}/Resources/"

group "Dependencies"
	include "Dependencies/ImGui"
	include "Dependencies/tinyxml2"
	include "Dependencies/tracy"
	include "Dependencies/lua"
	include "Dependencies/freetype"
	include "Dependencies/soloud"
	include "Dependencies/assimp"
group ""

group "Dependencies/Prebuilt"
	include "Dependencies/stb_image"
	include "Dependencies/sol"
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
