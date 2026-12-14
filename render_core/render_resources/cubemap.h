#pragma once
#include <array>
#include <filesystem>
#include <glad/glad.h>

class Cubemap
{
public:
	using Faces = std::array<std::filesystem::path, 6>;

	explicit Cubemap() = default;
	Cubemap(const Faces& faces);

	~Cubemap();

	Cubemap(const Cubemap& other) = delete;
	Cubemap& operator=(const Cubemap& other) = delete;

	Cubemap(Cubemap&& other) noexcept;
	Cubemap& operator=(Cubemap&& other) noexcept;

	bool isValid() const { return texture_ > 0; }

	void bind() const;

private:
	GLuint texture_ = 0;
};