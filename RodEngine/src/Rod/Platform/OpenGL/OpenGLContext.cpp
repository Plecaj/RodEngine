#include "rdpch.h"

#include "OpenGLContext.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Utils/FunctionPointerCast.h"

#ifdef TRACY_ENABLE
	#include "OpenGLProfiler.h"
#endif

#include <GLFW/glfw3.h>
#include <glad/glad.h>

#include <stdexcept>

namespace Rod {

#ifdef TRACY_ENABLE
	namespace {
		auto ProfileWindow() noexcept -> const GLFWwindow*&
		{
			static thread_local const GLFWwindow* s_Window = nullptr;
			return s_Window;
		}
	}

	auto Profiling::HasCurrentGpuContext() noexcept -> bool
	{
		const auto* window = ProfileWindow();
		return window != nullptr && window == glfwGetCurrentContext();
	}
#endif

	OpenGLContext::OpenGLContext(GLFWwindow* windowHandle) : m_WindowHandle(windowHandle)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!windowHandle)
			throw std::invalid_argument("OpenGL window handle required");

		glfwMakeContextCurrent(m_WindowHandle);
		const int status =
		    gladLoadGLLoader([](const char* name) { return FunctionPointerCast<void*>(glfwGetProcAddress(name)); });
		if (!status)
			throw std::runtime_error("OpenGL loader initialization failed");

		// NOLINTBEGIN(cppcoreguidelines-pro-type-reinterpret-cast)
		Log::Core().info("OpenGL Info:");
		Log::Core().info("	Vendor: {0}", reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
		Log::Core().info("	Renderer: {0}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
		Log::Core().info("	Version: {0}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
		// NOLINTEND(cppcoreguidelines-pro-type-reinterpret-cast)

		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(
		    [](GLenum, GLenum, GLuint, GLenum severity, GLsizei, const GLchar* message, const void*) {
			    if (severity == GL_DEBUG_SEVERITY_HIGH)
			    {
				    Log::Core().error("GL DEBUG HIGH: {0}", message);
			    }
			    else if (severity == GL_DEBUG_SEVERITY_MEDIUM)
			    {
				    Log::Core().warn("GL DEBUG MEDIUM: {0}", message);
			    }
		    },
		    nullptr);

#ifdef TRACY_ENABLE
		GLint timestampBits = 0;
		glGetQueryiv(GL_TIMESTAMP, GL_QUERY_COUNTER_BITS, &timestampBits);
		if (timestampBits > 0)
		{
			m_ProfileContext = std::make_unique<tracy::GpuCtx>();
			tracy::GetGpuCtx().ptr = m_ProfileContext.get();
			ProfileWindow() = m_WindowHandle;
		}
#endif
	}

#ifdef TRACY_ENABLE
	OpenGLContext::~OpenGLContext()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (ProfileWindow() == m_WindowHandle)
		{
			tracy::GetGpuCtx().ptr = nullptr;
			ProfileWindow() = nullptr;
		}
	}
#endif

	void OpenGLContext::SwapBuffers()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

#ifdef TRACY_ENABLE
		if (m_ProfileContext != nullptr && m_WindowHandle == glfwGetCurrentContext())
			m_ProfileContext->Collect();
#endif
		glfwSwapBuffers(m_WindowHandle);
	}

}
