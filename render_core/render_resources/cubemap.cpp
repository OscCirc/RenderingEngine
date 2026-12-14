#include "render_resources/cubemap.h"
#include "image/stb_image.h"
#include <string>
#include <memory>
#include <utility>
#include <stdexcept>

Cubemap::Cubemap(const Faces& faces)
{
	glGenTextures(1, &texture_);
	glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);

	try {
		stbi_set_flip_vertically_on_load(false);
		int faceSize = 0;

		for (int i = 0; i < 6; i++)
		{
			const std::string path = faces[i].string();
			int width = 0, height = 0;

			std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
				stbi_load(path.c_str(), &width, &height, nullptr, STBI_rgb_alpha),
				stbi_image_free
			);

			if (!pixels)
				throw std::runtime_error("Failed to load cubemap face: " + path);

			if (width != height || (i > 0 && faceSize != width))
				throw std::runtime_error("Cubemap face size mismatch: " + path);

			faceSize = width;
			const GLenum face = GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i);
			glTexImage2D(face, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());

			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		}
	}
	catch (...)
	{
		glDeleteTextures(1, &texture_);
		throw;
	}

	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

Cubemap::~Cubemap()
{
	if(texture_)
		glDeleteTextures(1, &texture_);
}

Cubemap::Cubemap(Cubemap&& other) noexcept
	: texture_(std::exchange(other.texture_, 0))
{}

Cubemap& Cubemap::operator=(Cubemap && other) noexcept
{
	if (texture_)
		glDeleteTextures(1, &texture_);
	std::swap(texture_, other.texture_);

	return *this;
}

void Cubemap::bind() const
{
	glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
}
