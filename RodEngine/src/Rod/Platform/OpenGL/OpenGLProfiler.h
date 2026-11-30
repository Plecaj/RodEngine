#pragma once

#include "Rod/Core/Profiler.h"

#ifdef TRACY_ENABLE
	#include <glad/glad.h>

	#include <tracy/TracyOpenGL.hpp>
#endif

namespace Rod::Profiling {

#ifdef TRACY_ENABLE
	[[nodiscard]] auto HasCurrentGpuContext() noexcept -> bool;
#endif

	template <const auto& Source>
	class [[nodiscard]] GpuZone
	{
	public:
		GpuZone() noexcept = default;
		~GpuZone() = default;
		GpuZone(const GpuZone&) = delete;
		auto operator=(const GpuZone&) -> GpuZone& = delete;
		GpuZone(GpuZone&&) = delete;
		auto operator=(GpuZone&&) -> GpuZone& = delete;

	private:
#ifdef TRACY_ENABLE
		// NOLINTNEXTLINE(readability-redundant-parentheses)
		tracy::GpuCtxScope m_Zone{&Source, HasCurrentGpuContext()};
#endif
	};
}
