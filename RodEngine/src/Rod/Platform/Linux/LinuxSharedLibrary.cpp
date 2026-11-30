#include "rdpch.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Utils/SharedLibrary.h"

#include <dlfcn.h>
#include <stdexcept>

namespace Rod {

	SharedLibrary::SharedLibrary(const std::filesystem::path& path)
	    : m_Handle(dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL))
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!m_Handle)
			throw std::runtime_error("Library load failed '" + path.string() + "': " + dlerror());
	}

	void SharedLibrary::Close() noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_Handle)
		{
			dlclose(m_Handle);
			m_Handle = nullptr;
		}
	}

	auto SharedLibrary::GetFunction(const char* name) const noexcept -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return m_Handle ? dlsym(m_Handle, name) : nullptr;
	}

}
