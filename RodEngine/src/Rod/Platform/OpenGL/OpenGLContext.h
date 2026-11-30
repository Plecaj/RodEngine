#pragma once

#include "Rod/Renderer/GraphicsContext.h"

#include <GLFW/glfw3.h>
#include <glad/glad.h>

#ifdef TRACY_ENABLE
	#include <memory>

namespace tracy {
	class GpuCtx;
}
#endif

namespace Rod {

	class OpenGLContext : public GraphicsContext
	{
	public:
		explicit OpenGLContext(GLFWwindow* windowHandle);
#ifdef TRACY_ENABLE
		~OpenGLContext() override;
#else
		~OpenGLContext() override = default;
#endif
		OpenGLContext(const OpenGLContext&) = delete;
		auto operator=(const OpenGLContext&) -> OpenGLContext& = delete;
		OpenGLContext(OpenGLContext&&) = delete;
		auto operator=(OpenGLContext&&) -> OpenGLContext& = delete;

		void SwapBuffers() override;

	private:
		GLFWwindow* m_WindowHandle;
#ifdef TRACY_ENABLE
		std::unique_ptr<tracy::GpuCtx> m_ProfileContext;
#endif
	};

}
