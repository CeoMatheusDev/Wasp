/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <tracy/Tracy.hpp>

// GPU profiling zones (TracyOpenGL/TracyVulkan) were removed with the
// OpenGL backend. TracyGpuZone is kept as a CPU zone so existing call
// sites keep compiling without behavioural changes. It uses its own
// variable name (instead of ZoneScopedN's) so it can coexist with a
// ZoneScoped in the same scope, which several call sites do.
#ifndef TracyGpuZone
#define TracyGpuZone(name) ZoneNamedN(___tracy_gpu_scoped_zone, name, true)
#endif
