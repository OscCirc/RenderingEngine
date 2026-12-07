#pragma once
#include <glad/glad.h>

class RenderTarget
{
public:
	RenderTarget();
	~RenderTarget();

	RenderTarget(const RenderTarget& other) = delete;
	RenderTarget& operator=(const RenderTarget& other) = delete;

	void bindForDrawing(int width, int height);
	GLuint colorTexture() { return color_; }
private:
	GLuint fbo_ = 0;
	GLuint color_ = 0;
	GLuint depthStencil_ = 0;
	int width_ = 0;
	int height_ = 0;
};