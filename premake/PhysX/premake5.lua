-- PhysX SDK (CPU only) built from the Dependencies/PhysX submodule.
-- The SDK is huge and ships its own CMake build system; this project compiles
-- the CPU sources directly so that the whole workspace keeps building with
-- premake, like every other dependency.

project "PhysX"
	kind "StaticLib"
	language "C++"
	cppdialect "C++14"
	targetdir (outputdir .. "%{cfg.buildcfg}/%{prj.name}")
	objdir (objoutdir .. "%{cfg.buildcfg}/%{prj.name}")
	warnings "Off"
	staticruntime "Off"

	defines {
		"PX_PHYSX_STATIC_LIB",
		"PX_PUBLIC_RELEASE=1",
		"DISABLE_CUDA_PHYSX",
		"PX_SUPPORT_PVD=0",
		"PX_SUPPORT_OMNI_PVD=0",
		"PX_NVTX=0",
	}

	files {
		dependdir .. "PhysX-5.9.1/source/**.cpp",
	}

	removefiles {
		-- GPU / CUDA only
		dependdir .. "PhysX-5.9.1/source/cudamanager/**",
		dependdir .. "PhysX-5.9.1/source/gpuarticulation/**",
		dependdir .. "PhysX-5.9.1/source/gpubroadphase/**",
		dependdir .. "PhysX-5.9.1/source/gpucommon/**",
		dependdir .. "PhysX-5.9.1/source/gpunarrowphase/**",
		dependdir .. "PhysX-5.9.1/source/gpusimulationcontroller/**",
		dependdir .. "PhysX-5.9.1/source/gpusolver/**",
		dependdir .. "PhysX-5.9.1/source/physxgpu/**",
		-- Not used by the engine
		dependdir .. "PhysX-5.9.1/source/physxvehicle/**",
		dependdir .. "PhysX-5.9.1/source/compiler/**",
		-- GPU-only extensions
		dependdir .. "PhysX-5.9.1/source/physxextensions/src/ExtDeformableSkinning.cpp",
		dependdir .. "PhysX-5.9.1/source/physxextensions/src/ExtParticleExt.cpp",
	}

	includedirs {
		dependdir .. "PhysX-5.9.1/include",
		dependdir .. "PhysX-5.9.1/pvdruntime/include",
		dependdir .. "PhysX-5.9.1/source/common/include",
		dependdir .. "PhysX-5.9.1/source/common/src",
		dependdir .. "PhysX-5.9.1/source/geomutils/include",
		dependdir .. "PhysX-5.9.1/source/geomutils/src",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/ccd",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/common",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/contact",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/convex",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/distance",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/gjk",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/hf",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/intersection",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/mesh",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/pcm",
		dependdir .. "PhysX-5.9.1/source/geomutils/src/sweep",
		dependdir .. "PhysX-5.9.1/source/physxgpu/include",
		dependdir .. "PhysX-5.9.1/source/immediatemode/include",
		dependdir .. "PhysX-5.9.1/source/lowlevel/api/include",
		dependdir .. "PhysX-5.9.1/source/lowlevel/common/include",
		dependdir .. "PhysX-5.9.1/source/lowlevel/common/include/collision",
		dependdir .. "PhysX-5.9.1/source/lowlevel/common/include/pipeline",
		dependdir .. "PhysX-5.9.1/source/lowlevel/common/include/utils",
		dependdir .. "PhysX-5.9.1/source/lowlevel/software/include",
		dependdir .. "PhysX-5.9.1/source/lowlevelaabb/include",
		dependdir .. "PhysX-5.9.1/source/lowlevelaabb/src",
		dependdir .. "PhysX-5.9.1/source/lowleveldynamics/include",
		dependdir .. "PhysX-5.9.1/source/lowleveldynamics/shared",
		dependdir .. "PhysX-5.9.1/source/lowleveldynamics/src",
		dependdir .. "PhysX-5.9.1/source/omnipvd",
		dependdir .. "PhysX-5.9.1/source/physx/src",
		dependdir .. "PhysX-5.9.1/source/physxextensions/src",
		dependdir .. "PhysX-5.9.1/source/physxextensions/src/serialization/Binary",
		dependdir .. "PhysX-5.9.1/source/physxextensions/src/serialization/File",
		dependdir .. "PhysX-5.9.1/source/physxextensions/src/serialization/Xml",
		dependdir .. "PhysX-5.9.1/source/physxmetadata/core/include",
		dependdir .. "PhysX-5.9.1/source/physxmetadata/extensions/include",
		dependdir .. "PhysX-5.9.1/source/pvd/include",
		dependdir .. "PhysX-5.9.1/source/filebuf/include",
		dependdir .. "PhysX-5.9.1/source/scenequery/include",
		dependdir .. "PhysX-5.9.1/source/simulationcontroller/include",
		dependdir .. "PhysX-5.9.1/source/simulationcontroller/src",
		dependdir .. "PhysX-5.9.1/source/task/include",
	}

	-- Definitions that only apply to a couple of translation units.
	filter { "files:**/physxcooking/src/**" }
		defines { "PX_COOKING" }

	filter { "files:**/task/src/**" }
		defines { "_LIB" }

	filter "system:linux"
		removefiles {
			dependdir .. "PhysX-5.9.1/source/**/windows/**",
		}
		includedirs {
			dependdir .. "PhysX-5.9.1/include/foundation/linux",
		}
		defines {
			"_GLIBCXX_USE_CXX11_ABI=1",
			"PX_PHYSX_GPU_SHARED_LIB_NAME=libPhysXGpu_64.so",
		}
		buildoptions {
			"-fno-exceptions",
			"-fno-rtti",
			"-fPIC",
			"-ffunction-sections",
			"-fdata-sections",
			"-fvisibility=hidden",
			"-fno-strict-aliasing",
		}
		links {
			"dl",
			"pthread",
		}

	-- GCC only: PhysX's OmniPVD sampler needs relaxed template diagnostics.
	-- Clang (the workspace Linux toolset) compiles it without any extra flag.
	filter { "system:linux", "toolset:gcc", "files:**/omnipvd/OmniPvdPxSampler.cpp" }
		buildoptions { "-fpermissive", "-Wno-error" }

	filter "system:windows"
		removefiles {
			dependdir .. "PhysX-5.9.1/source/**/unix/**",
			dependdir .. "PhysX-5.9.1/source/**/linux/**",
		}
		includedirs {
			dependdir .. "PhysX-5.9.1/include/foundation/windows",
			dependdir .. "PhysX-5.9.1/source/common/include/windows",
			dependdir .. "PhysX-5.9.1/source/common/src/windows",
			dependdir .. "PhysX-5.9.1/source/lowlevel/software/include/windows",
			dependdir .. "PhysX-5.9.1/source/lowlevel/common/include/pipeline/windows",
			dependdir .. "PhysX-5.9.1/source/lowleveldynamics/include/windows",
			dependdir .. "PhysX-5.9.1/source/lowlevelaabb/windows/include",
			dependdir .. "PhysX-5.9.1/source/lowlevel/windows/include",
		}
		defines {
			"WIN32",
			"WIN64",
			"_CRT_SECURE_NO_DEPRECATE",
			"_CRT_NONSTDC_NO_DEPRECATE",
			"_WINSOCK_DEPRECATED_NO_WARNINGS",
			"PX_PHYSX_GPU_SHARED_LIB_NAME=PhysXGpu_64.dll",
		}
		buildoptions {
			"/EHs-c-",
			"/GR-",
		}

	filter { "configurations:Debug" }
		defines { "PX_DEBUG=1", "PX_CHECKED=1" }
		symbols "On"

	filter { "configurations:Release or configurations:Publish" }
		defines { "NDEBUG" }
		optimize "On"
