#include "rdpch.h"

#include "OpenGLFrameBuffer.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Renderer/FrameBuffer.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <array>
#include <ranges>
#include <stdexcept>

namespace Rod {

	namespace {

		auto TextureTarget(bool multisampled) -> GLenum
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			return multisampled ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
		}

		void CreateTextures(bool multisampled, uint32_t* outID, uint32_t count)
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			glCreateTextures(TextureTarget(multisampled), static_cast<GLsizei>(count), outID);
		}

		void BindTexture(bool multisampled, uint32_t id)
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			glBindTexture(TextureTarget(multisampled), id);
		}

		void AttachColorTexture(
		    uint32_t id,
		    const FramebufferSpecification& spec,
		    GLenum internalFormat,
		    GLenum format,
		    int index)
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			const bool multisampled = spec.Samples > 1;
			if (multisampled)
			{
				glTexImage2DMultisample(
				    GL_TEXTURE_2D_MULTISAMPLE,
				    static_cast<GLsizei>(spec.Samples),
				    internalFormat,
				    static_cast<GLsizei>(spec.Width),
				    static_cast<GLsizei>(spec.Height),
				    GL_FALSE);
			}
			else
			{
				glTexImage2D(
				    GL_TEXTURE_2D,
				    0,
				    static_cast<GLint>(internalFormat),
				    static_cast<GLsizei>(spec.Width),
				    static_cast<GLsizei>(spec.Height),
				    0,
				    format,
				    GL_UNSIGNED_BYTE,
				    nullptr);

				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			}

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + index, TextureTarget(multisampled), id, 0);
		}

		void AttachDepthTexture(uint32_t id, const FramebufferSpecification& spec, FramebufferTextureFormat format)
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			const bool hasStencil = format == FramebufferTextureFormat::DEPTH24STENCIL8;
			const GLenum textureFormat = hasStencil ? GL_DEPTH24_STENCIL8 : GL_DEPTH_COMPONENT24;
			const GLenum attachmentType = hasStencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
			const bool multisampled = spec.Samples > 1;
			if (multisampled)
			{
				glTexImage2DMultisample(
				    GL_TEXTURE_2D_MULTISAMPLE,
				    static_cast<GLsizei>(spec.Samples),
				    textureFormat,
				    static_cast<GLsizei>(spec.Width),
				    static_cast<GLsizei>(spec.Height),
				    GL_FALSE);
			}
			else
			{
				glTexStorage2D(
				    GL_TEXTURE_2D,
				    1,
				    textureFormat,
				    static_cast<GLsizei>(spec.Width),
				    static_cast<GLsizei>(spec.Height));

				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_BORDER);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

				constexpr std::array borderColor = {1.0f, 1.0f, 1.0f, 1.0f};
				glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor.data());
			}

			glFramebufferTexture2D(GL_FRAMEBUFFER, attachmentType, TextureTarget(multisampled), id, 0);
		}

		auto IsDepthFormat(FramebufferTextureFormat format) -> bool
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			switch (format)
			{
				case FramebufferTextureFormat::DEPTH24STENCIL8:
				case FramebufferTextureFormat::DEPTH24:
					return true;
				case FramebufferTextureFormat::None:
				case FramebufferTextureFormat::RGBA8:
				case FramebufferTextureFormat::RedInteger:
					break;
			}

			return false;
		}

	}

	OpenGLFramebuffer::OpenGLFramebuffer(FramebufferSpecification spec) : m_Specification(std::move(spec))
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		for (auto attachmentSpec : m_Specification.Attachments.Attachments)
		{
			if (IsDepthFormat(attachmentSpec.TextureFormat))
			{
				m_DepthAttachmentSpecification = attachmentSpec;
			}
			else
			{
				m_ColorAttachmentSpecifications.emplace_back(attachmentSpec.TextureFormat);
			}
		}

		Invalidate();
	}

	OpenGLFramebuffer::~OpenGLFramebuffer()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		glDeleteFramebuffers(1, &m_RendererID);
		glDeleteTextures(static_cast<GLsizei>(m_ColorAttachments.size()), m_ColorAttachments.data());
		glDeleteTextures(1, &m_DepthAttachment);
	}

	void OpenGLFramebuffer::Invalidate()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_RendererID != 0)
		{
			glDeleteFramebuffers(1, &m_RendererID);
			glDeleteTextures(static_cast<GLsizei>(m_ColorAttachments.size()), m_ColorAttachments.data());
			glDeleteTextures(1, &m_DepthAttachment);

			m_ColorAttachments.clear();
			m_DepthAttachment = 0;
		}

		glCreateFramebuffers(1, &m_RendererID);
		glBindFramebuffer(GL_FRAMEBUFFER, m_RendererID);
		const bool multisample = m_Specification.Samples > 1;

		if (!m_ColorAttachmentSpecifications.empty())
		{
			m_ColorAttachments.resize(m_ColorAttachmentSpecifications.size());
			CreateTextures(multisample, m_ColorAttachments.data(), static_cast<uint32_t>(m_ColorAttachments.size()));

			const auto attachments = std::views::zip(m_ColorAttachments, m_ColorAttachmentSpecifications);
			for (const auto [index, attachment] : std::views::enumerate(attachments))
			{
				const auto& [id, spec] = attachment;
				BindTexture(multisample, id);
				switch (spec.TextureFormat)
				{
					case FramebufferTextureFormat::RGBA8:
						AttachColorTexture(id, m_Specification, GL_RGBA8, GL_RGBA, static_cast<int>(index));
						break;
					case FramebufferTextureFormat::RedInteger:
						AttachColorTexture(id, m_Specification, GL_R32I, GL_RED_INTEGER, static_cast<int>(index));
						break;
					case FramebufferTextureFormat::None:
					case FramebufferTextureFormat::DEPTH24:
					case FramebufferTextureFormat::DEPTH24STENCIL8:
						break;
				}
			}
		}

		if (m_DepthAttachmentSpecification.TextureFormat != FramebufferTextureFormat::None)
		{
			CreateTextures(multisample, &m_DepthAttachment, 1);
			BindTexture(multisample, m_DepthAttachment);
			switch (m_DepthAttachmentSpecification.TextureFormat)
			{
				case FramebufferTextureFormat::DEPTH24STENCIL8:
				case FramebufferTextureFormat::DEPTH24:
					AttachDepthTexture(
					    m_DepthAttachment,
					    m_Specification,
					    m_DepthAttachmentSpecification.TextureFormat);
					break;
				case FramebufferTextureFormat::None:
				case FramebufferTextureFormat::RGBA8:
				case FramebufferTextureFormat::RedInteger:
					break;
			}
		}

		if (m_ColorAttachments.size() > 1)
		{
			constexpr auto buffers = std::to_array<GLenum>(
			    {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3});
			RD_CORE_ASSERT(m_ColorAttachments.size() <= buffers.size(), "Only 4 color attachment are supported");
			glDrawBuffers(static_cast<GLsizei>(m_ColorAttachments.size()), buffers.data());
		}
		else if (m_ColorAttachments.empty())
		{
			glDrawBuffer(GL_NONE);
			glReadBuffer(GL_NONE);
		}

		RD_CORE_ASSERT(
		    glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
		    "Framebuffer is incomplete!");
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void OpenGLFramebuffer::Bind()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		glBindFramebuffer(GL_FRAMEBUFFER, m_RendererID);
		glViewport(0, 0, static_cast<GLsizei>(m_Specification.Width), static_cast<GLsizei>(m_Specification.Height));
	}

	void OpenGLFramebuffer::Unbind()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void OpenGLFramebuffer::Resize(uint32_t width, uint32_t height)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		constexpr uint32_t maxFramebufferSize = 8192;
		if (width == 0 || height == 0 || width > maxFramebufferSize || height > maxFramebufferSize)
		{
			Log::Core().warn("Attempted to change framebuffer size to: {0}, {1}", width, height);
			return;
		}

		m_Specification.Width = width;
		m_Specification.Height = height;

		Invalidate();
	}

	auto OpenGLFramebuffer::ReadPixel(uint32_t attachmentIndex, int x, int y) -> int
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		RD_CORE_ASSERT(
		    attachmentIndex < m_ColorAttachments.size(),
		    "Attachment index cannot be greater than ColorAttachments.size()");

		glReadBuffer(GL_COLOR_ATTACHMENT0 + attachmentIndex);
		int pixelData{};
		glReadPixels(x, y, 1, 1, GL_RED_INTEGER, GL_INT, &pixelData);
		return pixelData;
	}

	void OpenGLFramebuffer::ClearColorAttachment(uint32_t attachmentIndex, const glm::vec4& color)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_ColorAttachmentSpecifications.at(attachmentIndex).TextureFormat != FramebufferTextureFormat::RGBA8)
			throw std::invalid_argument("Floating-point clear requires an RGBA8 color attachment");

		glClearNamedFramebufferfv(m_RendererID, GL_COLOR, static_cast<GLint>(attachmentIndex), glm::value_ptr(color));
	}

	void OpenGLFramebuffer::ClearColorAttachment(uint32_t attachmentIndex, int value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_ColorAttachmentSpecifications.at(attachmentIndex).TextureFormat != FramebufferTextureFormat::RedInteger)
			throw std::invalid_argument("Integer clear requires a RedInteger color attachment");

		const std::array<GLint, 4> color{value};
		glClearNamedFramebufferiv(m_RendererID, GL_COLOR, static_cast<GLint>(attachmentIndex), color.data());
	}

	void OpenGLFramebuffer::BindDepthAttachment(uint32_t slot) const
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		RD_CORE_ASSERT(m_DepthAttachment, "Framebuffer has no depth attachment");
		glBindTextureUnit(slot, m_DepthAttachment);
	}

}
