#include "render_resources/shadow_map.h"
#include <stdexcept>
#include <string>

ShadowMap::ShadowMap()
{
	glGenTextures(1, &depth_);
	glBindTexture(GL_TEXTURE_2D, depth_);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, Resolution, Resolution, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	const float border[] = { 1.0, 1.0, 1.0, 1.0 };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
	glBindTexture(GL_TEXTURE_2D, 0);

	glGenFramebuffers(1, &fbo_);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_, 0);

	// Do not write color attachment in fragment shader.
	// Do not read any color attachment from this buffer.
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		glDeleteFramebuffers(1, &fbo_);
		glDeleteTextures(1, &depth_);

		throw std::runtime_error("Shadow buffer incomplete: " + std::to_string(status));
	}
}

ShadowMap::~ShadowMap()
{
	glDeleteFramebuffers(1, &fbo_);
	glDeleteTextures(1, &depth_);
}

void ShadowMap::bindForDrawing() const
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
	glViewport(0, 0, Resolution, Resolution);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}
