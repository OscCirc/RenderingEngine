#pragma once
#include <array>
#include <filesystem>
#include <glad/glad.h>

class Cubemap
{
public:
	using Faces = std::array<std::filesystem::path, 6>;

	Cubemap(const Faces& faces);

	~Cubemap();

	Cubemap(const Cubemap& other) = delete;
	Cubemap& operator=(const Cubemap& other) = delete;

	void bind() const;

private:
	GLuint texture_;
};