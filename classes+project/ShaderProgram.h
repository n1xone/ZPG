
#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

class ShaderProgram
{
public:
    ShaderProgram(const char* vertexPath, const char* fragmentPath);
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    void use() const;
    static void unuse();

    void setUniform(const char* name, float value) const; //time, intensity, scale
    void setUniform(const char* name, float x, float y, float z) const; // position, color, direction
    void setUniform(const char* name, const glm::mat4& matrix) const; // model, view, projection
    void setUniform(const char* name, int value) const; //light count, texture unit, flag

private:
    static GLuint compile(GLenum type, const char* path);
    GLint uniformLocation(const char* name) const;

    GLuint program_ = 0;
};
