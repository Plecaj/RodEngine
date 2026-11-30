#pragma once

#include "Rod/Core/Core.h"
#include "Rod/Core/Profiler.h"

#include <stb_image.h>

namespace Rod {
	struct StbiImageDeleter
	{
		void operator()(stbi_uc* pixels) const noexcept
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			stbi_image_free(pixels);
		}
	};

	using ImagePixels = Scope<stbi_uc, StbiImageDeleter>;
}
