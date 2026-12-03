#include "render_resources/render_target.h"
#include <stdexcept>
#include <string>

RenderTarget::RenderTarget()
{
	glGenFramebuffers(1, &fbo_);
	glGenTextures(1, &color_);
	glGenRenderbuffers(1, &depthStencil_);
}

RenderTarget::~RenderTarget()
{
	glDeleteFramebuffers(1, &fbo_);
	glDeleteTextures(1, &color_);
	glDeleteRenderbuffers(1, &depthStencil_);
}

void RenderTarget::bindForDrawing(int width, int height)
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
	if (width_ != width && height_ != height)
	{
		glBindTexture(GL_TEXTURE_2D, color_);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_, 0);
		glBindTexture(GL_TEXTURE_2D, 0);

		glBindRenderbuffer(GL_RENDERBUFFER, depthStencil_);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthStencil_);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);

		const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		if (status != GL_FRAMEBUFFER_COMPLETE)
			throw std::runtime_error("Scene framebuffer incomplete: " + std::to_string(status));
	}
	
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	width_ = width;
	height_ = height;
}




