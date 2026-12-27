-- SDL3 (windowing / inputs) built from the Dependencies/SDL3 submodule.
-- SDL ships a CMake build; this project compiles the C sources directly with
-- premake so the whole workspace keeps building the same way, like PhysX.
--
-- Generated build configuration headers live next to this file, in two
-- layouts because SDL includes them both ways:
--   linux/SDL_build_config.h          (for SDL's own "#include \"SDL_build_config.h\"")
--   linux/SDL3/SDL_build_config.h     (for consumers' "#include <SDL3/SDL_build_config.h>")
-- (same for SDL_revision.h, and for windows/). The per-platform directory
-- is placed first on the include path so these resolve instead of the
-- files CMake would generate. The two copies must be kept identical.
--
-- Enabled drivers (see the config headers for the full list):
--   Video:   X11 (dlopen) + Windows, always Vulkan capable, dummy/offscreen
--   Audio:   dummy (+ WASAPI/disk on Windows) -- WaspEngine mixes via SoLoud
--   Render:  software + Vulkan
-- Wayland/KMSDRM/HIDAPI are intentionally disabled to avoid extra development
-- headers (wayland-client, libdrm, hidapi) being required at build time.

project "SDL3"
	kind "StaticLib"
	language "C"
	cdialect "C17"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"

	defines {
		"SDL_BUILDING_LIBRARY",
	}

	files {
		dependdir .. "SDL3-3.2.30/src/**.c",
		dependdir .. "SDL3-3.2.30/src/**.h",
	}

	-- Drivers that are never compiled by WaspEngine (disabled in the config
	-- headers above, or for platforms we don't target). Everything else is
	-- kept and guarded by SDL's own driver macros.
	removefiles {
		-- Tests / tooling
		dependdir .. "SDL3-3.2.30/src/test/**",
		-- IME backends: only compiled by CMake when SDL_USE_IME is on
		-- (our generated config keeps it off, and they need DBus headers)
		dependdir .. "SDL3-3.2.30/src/core/linux/SDL_fcitx.c",
		dependdir .. "SDL3-3.2.30/src/core/linux/SDL_ibus.c",
		dependdir .. "SDL3-3.2.30/src/core/linux/SDL_ime.c",
		dependdir .. "SDL3-3.2.30/src/core/linux/SDL_system_theme.c", -- needs DBus headers
		dependdir .. "SDL3-3.2.30/src/hidapi/*/**", -- joystick HIDAPI is off in our config (needs libusb headers)
		-- Remaining non-target platforms (consoles, Emscripten, GDK, Haiku,
		-- RISC OS, QNX, Vita, ...): never compiled on Linux/Windows desktop.
		-- Several of their TUs are not fully guarded and include platform
		-- headers that do not exist elsewhere.
		dependdir .. "SDL3-3.2.30/src/main/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/main/gdk/**",
		dependdir .. "SDL3-3.2.30/src/main/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/main/ps2/**",
		dependdir .. "SDL3-3.2.30/src/main/psp/**",
		dependdir .. "SDL3-3.2.30/src/misc/haiku/**",
		dependdir .. "SDL3-3.2.30/src/misc/riscos/**",
		dependdir .. "SDL3-3.2.30/src/misc/vita/**",
		dependdir .. "SDL3-3.2.30/src/io/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/thread/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/thread/ps2/**",
		dependdir .. "SDL3-3.2.30/src/thread/psp/**",
		dependdir .. "SDL3-3.2.30/src/thread/vita/**",
		dependdir .. "SDL3-3.2.30/src/time/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/time/ps2/**",
		dependdir .. "SDL3-3.2.30/src/time/psp/**",
		dependdir .. "SDL3-3.2.30/src/time/vita/**",
		dependdir .. "SDL3-3.2.30/src/timer/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/timer/ps2/**",
		dependdir .. "SDL3-3.2.30/src/timer/psp/**",
		dependdir .. "SDL3-3.2.30/src/timer/vita/**",
		dependdir .. "SDL3-3.2.30/src/tray/cocoa/**",
		dependdir .. "SDL3-3.2.30/src/locale/haiku/**",
		dependdir .. "SDL3-3.2.30/src/hidapi/android/**",
		dependdir .. "SDL3-3.2.30/test/**",
		-- Platforms we don't target
		dependdir .. "SDL3-3.2.30/src/core/android/**",
		dependdir .. "SDL3-3.2.30/src/core/gdk/**",
		dependdir .. "SDL3-3.2.30/src/core/haiku/**",
		dependdir .. "SDL3-3.2.30/src/core/freebsd/**",
		dependdir .. "SDL3-3.2.30/src/core/openbsd/**",
		dependdir .. "SDL3-3.2.30/src/locale/android/**",
		dependdir .. "SDL3-3.2.30/src/locale/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/locale/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/locale/ps2/**",
		dependdir .. "SDL3-3.2.30/src/locale/psp/**",
		dependdir .. "SDL3-3.2.30/src/locale/vita/**",
		dependdir .. "SDL3-3.2.30/src/video/android/**",
		dependdir .. "SDL3-3.2.30/src/video/cocoa/**",
		dependdir .. "SDL3-3.2.30/src/video/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/video/haiku/**",
		dependdir .. "SDL3-3.2.30/src/video/kmsdrm/**",
		dependdir .. "SDL3-3.2.30/src/video/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/video/ps2/**",
		dependdir .. "SDL3-3.2.30/src/video/psp/**",
		dependdir .. "SDL3-3.2.30/src/video/qnx/**",
		dependdir .. "SDL3-3.2.30/src/video/riscos/**",
		dependdir .. "SDL3-3.2.30/src/video/vita/**",
		dependdir .. "SDL3-3.2.30/src/video/wayland/**",
		dependdir .. "SDL3-3.2.30/src/audio/aaudio/**",
		dependdir .. "SDL3-3.2.30/src/audio/alsa/**",
		dependdir .. "SDL3-3.2.30/src/audio/coreaudio/**",
		dependdir .. "SDL3-3.2.30/src/audio/directsound/**",
		dependdir .. "SDL3-3.2.30/src/audio/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/audio/haiku/**",
		dependdir .. "SDL3-3.2.30/src/audio/jack/**",
		dependdir .. "SDL3-3.2.30/src/audio/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/audio/netbsd/**",
		dependdir .. "SDL3-3.2.30/src/audio/openslES/**",
		dependdir .. "SDL3-3.2.30/src/audio/pipewire/**",
		dependdir .. "SDL3-3.2.30/src/audio/ps2/**",
		dependdir .. "SDL3-3.2.30/src/audio/psp/**",
		dependdir .. "SDL3-3.2.30/src/audio/pulseaudio/**",
		dependdir .. "SDL3-3.2.30/src/audio/qnx/**",
		dependdir .. "SDL3-3.2.30/src/audio/sndio/**",
		dependdir .. "SDL3-3.2.30/src/audio/vita/**",
		dependdir .. "SDL3-3.2.30/src/camera/android/**",
		dependdir .. "SDL3-3.2.30/src/camera/coremedia/**",
		dependdir .. "SDL3-3.2.30/src/camera/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/camera/mediafoundation/**",
		dependdir .. "SDL3-3.2.30/src/camera/pipewire/**",
		dependdir .. "SDL3-3.2.30/src/camera/v4l2/**",
		dependdir .. "SDL3-3.2.30/src/camera/vita/**",
		dependdir .. "SDL3-3.2.30/src/dialog/android/**",
		dependdir .. "SDL3-3.2.30/src/dialog/cocoa/**",
		dependdir .. "SDL3-3.2.30/src/dialog/haiku/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/android/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/cocoa/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/gdk/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/haiku/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/ps2/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/psp/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/riscos/**",
		dependdir .. "SDL3-3.2.30/src/filesystem/vita/**",
		dependdir .. "SDL3-3.2.30/src/gpu/d3d12/**",
		dependdir .. "SDL3-3.2.30/src/gpu/metal/**",
		dependdir .. "SDL3-3.2.30/src/haptic/android/**",
		dependdir .. "SDL3-3.2.30/src/haptic/darwin/**",
		dependdir .. "SDL3-3.2.30/src/joystick/android/**",
		dependdir .. "SDL3-3.2.30/src/joystick/apple/**",
		dependdir .. "SDL3-3.2.30/src/joystick/bsd/**",
		dependdir .. "SDL3-3.2.30/src/joystick/darwin/**",
		dependdir .. "SDL3-3.2.30/src/joystick/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/joystick/gdk/**",
		dependdir .. "SDL3-3.2.30/src/joystick/haiku/**",
		dependdir .. "SDL3-3.2.30/src/joystick/hidapi/**",
		dependdir .. "SDL3-3.2.30/src/joystick/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/joystick/ps2/**",
		dependdir .. "SDL3-3.2.30/src/joystick/psp/**",
		dependdir .. "SDL3-3.2.30/src/joystick/vita/**",
		dependdir .. "SDL3-3.2.30/src/misc/android/**",
		dependdir .. "SDL3-3.2.30/src/misc/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/misctrap/**",
		dependdir .. "SDL3-3.2.30/src/power/android/**",
		dependdir .. "SDL3-3.2.30/src/power/emscripten/**",
		dependdir .. "SDL3-3.2.30/src/power/haiku/**",
		dependdir .. "SDL3-3.2.30/src/power/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/power/ps2/**",
		dependdir .. "SDL3-3.2.30/src/power/psp/**",
		dependdir .. "SDL3-3.2.30/src/power/vita/**",
		dependdir .. "SDL3-3.2.30/src/render/direct3d/**",
		dependdir .. "SDL3-3.2.30/src/render/direct3d11/**",
		dependdir .. "SDL3-3.2.30/src/render/direct3d12/**",
		dependdir .. "SDL3-3.2.30/src/render/gpu/**",
		dependdir .. "SDL3-3.2.30/src/render/metal/**",
		dependdir .. "SDL3-3.2.30/src/render/opengl/**",
		dependdir .. "SDL3-3.2.30/src/render/opengles2/**",
		dependdir .. "SDL3-3.2.30/src/render/ps2/**",
		dependdir .. "SDL3-3.2.30/src/render/psp/**",
		dependdir .. "SDL3-3.2.30/src/render/vitagxm/**",
		dependdir .. "SDL3-3.2.30/src/sensor/android/**",
		dependdir .. "SDL3-3.2.30/src/sensor/coremotion/**",
		dependdir .. "SDL3-3.2.30/src/sensor/n3ds/**",
		dependdir .. "SDL3-3.2.30/src/sensor/ps2/**",
		dependdir .. "SDL3-3.2.30/src/sensor/psp/**",
		dependdir .. "SDL3-3.2.30/src/sensor/vita/**",
		dependdir .. "SDL3-3.2.30/src/storage/steam/**",
		-- Unguarded dummy fallbacks: locale/unix and misc/unix (Linux) or
		-- locale/windows and misc/windows (Windows) always provide these
		-- symbols, so the dummy copies would just duplicate them.
		dependdir .. "SDL3-3.2.30/src/locale/dummy/**",
		dependdir .. "SDL3-3.2.30/src/misc/dummy/**",
		dependdir .. "SDL3-3.2.30/src/timer/android/**",
		dependdir .. "SDL3-3.2.30/src/timer/haiku/**",
		dependdir .. "SDL3-3.2.30/src/video/SDL_egl.c",
	}

	-- Per-platform generated build config must come first on the include path
	filter { "system:windows" }
		includedirs { "windows" }
	filter { "system:linux" }
		includedirs { "linux" }
	filter {}

	includedirs {
		dependdir .. "SDL3-3.2.30/include",
		dependdir .. "SDL3-3.2.30/src",
	}

	filter { "system:windows" }
		characterset "Unicode"
		links {
			"advapi32",
			"imm32",
			"ole32",
			"oleaut32",
			"setupapi",
			"shlwapi",
			"uuid",
			"version",
			"winmm",
		}
	filter {}

	filter { "system:linux" }
		defines { "_GNU_SOURCE", "_REENTRANT" }
		removefiles {
			-- Windows-only drivers (kept on Windows; their headers are
			-- not available on Linux).
			dependdir .. "SDL3-3.2.30/src/**/windows/**",
			-- pthread provides cond/rwlock on Linux; the generic
			-- implementation is only used by the Windows thread backend.
			dependdir .. "SDL3-3.2.30/src/thread/generic/**",
		}
		filter {}

	filter { "system:windows" }
		removefiles {
			-- POSIX-only drivers (empty TUs on Windows; excluded for
			-- hygiene and to avoid unneeded header dependencies).
			dependdir .. "SDL3-3.2.30/src/**/linux/**",
			dependdir .. "SDL3-3.2.30/src/**/posix/**",
			dependdir .. "SDL3-3.2.30/src/**/x11/**",
			dependdir .. "SDL3-3.2.30/src/**/unix/**",
		}
	filter {}

	filter { "configurations:Debug" }
		defines { "DEBUG", "_DEBUG" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
