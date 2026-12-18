#include "render_resources/shader.h"

#include <filesystem>
#include <regex>
#include <stdexcept>

namespace {

    std::string readSource(const std::string& path)
    {
        std::ifstream file(path);
        if (!file)
            throw std::runtime_error("Failed to open shader file: " + path);

        std::stringstream ss;
        ss << file.rdbuf();
        if (!ss)
            throw std::runtime_error("Empty or unreadable shader file" + path);

        return ss.str();
    }

    std::string preprocessSource(const std::filesystem::path& path, int depth = 0)
    {
        constexpr int MaxIncludeDepth = 32;

        if (depth > MaxIncludeDepth)
        {
            throw std::runtime_error(
                "Shader include depth exceeded: " + path.string()
            );
        }

        std::istringstream input(readSource(path.string()));
        std::ostringstream output;

        static const std::regex includePattern(
            R"glsl(^\s*#\s*include\s+"([^"]+)"\s*(?://.*)?$)glsl"
        );

        std::string line;
        std::smatch match;

        while (std::getline(input, line))
        {
            if (std::regex_match(line, match, includePattern))
            {
                const std::filesystem::path includePath = (path.parent_path() / match[1].str()).lexically_normal();

                output << preprocessSource(includePath, depth + 1);
            }
            else
            {
                output << line << '\n';
            }
        }

        return output.str();
    }

    GLuint compileShader(int type, const std::string& source, const std::string& path)
    {
        const GLuint shader = glCreateShader(type);
        if (shader == 0)
            throw std::runtime_error("glCreateShader failed: " + path);

        const char* code = source.c_str();
        glShaderSource(shader, 1, &code, NULL);
        glCompileShader(shader);

        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled == GL_TRUE)
            return shader;

        char infolog[2048]{};
        glGetShaderInfoLog(shader, sizeof(infolog), nullptr, infolog);
        glDeleteShader(shader);
        throw std::runtime_error(
            "glCompileShader failed: \n" +
            path + "\n" + infolog
        );
    }
}

Shader::Shader(const char* vertexPath, const char* fragmentPath)
    : Shader(std::string(vertexPath), std::string(fragmentPath))
{}

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
{
    std::string vertexSource = preprocessSource(vertexPath);
    std::string fragmentSource = preprocessSource(fragmentPath);

    GLuint vertex = 0;
    GLuint fragment = 0;
    GLuint program = 0;

    try {
        vertex = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);

        program = glCreateProgram();
        if (!program)
            throw std::runtime_error("glCreateProgram failed");

        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);

        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked == GL_FALSE)
        {
            char infoLog[2048];
            glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
            throw std::runtime_error(
                "Failed to link " + vertexPath + " + " + fragmentPath + ":\n" + infoLog);
        }
    }
    catch (...)
    {
        if (program != 0)    glDeleteProgram(program);
        if (fragment != 0)   glDeleteShader(fragment);
        if (vertex != 0)     glDeleteShader(vertex);

        throw;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    ID = program;
}

Shader::~Shader()
{
    glDeleteProgram(ID);
}