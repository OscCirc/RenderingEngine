#pragma once
#include "glad/glad.h"

class ShadowMap
{
public:
	static constexpr int Resolution = 1024;

	ShadowMap();
	~ShadowMap();

	ShadowMap(const ShadowMap& other) = delete;
	ShadowMap& operator=(const ShadowMap& other) = delete;

	void bindForDrawing() const;

	const GLuint getDepthTexture() const { return depth_; }

private:
	GLuint fbo_ = 0;
	GLuint depth_ = 0;
};