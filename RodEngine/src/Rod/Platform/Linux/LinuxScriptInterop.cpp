#include "rdpch.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Scripting/ScriptInterop.h"

#include <cstdlib>

namespace Rod::ScriptInterop {

	auto Allocate(std::size_t size) noexcept -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		// NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
		return std::malloc(size);
	}

	void Free(void* buffer) noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		// NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
		std::free(buffer);
	}

	auto ToHostString(const std::string& value) -> std::filesystem::path::string_type
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return value;
	}

}
