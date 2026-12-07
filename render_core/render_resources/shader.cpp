#include "render_resources/shader.h"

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
    std::string vertexSource = readSource(vertexPath);
    std::string fragmentSource = readSource(fragmentPath);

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