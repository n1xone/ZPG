#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

class Model
{
public:
    static constexpr unsigned int MaxObjectID = 255;

    // Vertices contain position and color (or normal), optionally followed by normals.
    Model(const float* vertices, GLsizeiptr sizeInBytes, int floatsPerVertex = 6,
          int attributeOffset = 3);
    ~Model();

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    void draw(unsigned int objectID) const;

    void setInstances(const std::vector<glm::mat4>& matrices);
    void drawInstanced(unsigned int objectID) const;

private:
    GLuint instanceVbo_ = 0;
    GLsizei instanceCount_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLsizei vertexCount_ = 0;
};
