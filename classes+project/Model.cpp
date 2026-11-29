#include "Model.h"
#include <stdexcept>

Model::Model(const float* vertices, GLsizeiptr sizeInBytes, int floatsPerVertex,
             int attributeOffset)
    : vertexCount_(static_cast<GLsizei>(sizeInBytes / sizeof(float) / floatsPerVertex))
{
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, vertices, GL_STATIC_DRAW);

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, floatsPerVertex * sizeof(float), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, floatsPerVertex * sizeof(float),
                          reinterpret_cast<void*>(attributeOffset * sizeof(float)));
    if (floatsPerVertex == 8)
    {
        glEnableVertexAttribArray(2);

        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                              reinterpret_cast<void*>(6 * sizeof(float)));
    }
}

Model::~Model()
{
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &instanceVbo_);
}

void Model::draw(unsigned int objectID) const
{
    if (objectID > MaxObjectID)
        throw std::out_of_range("Object ID exceeds the 8-bit stencil buffer");

    glStencilFunc(GL_ALWAYS, objectID, 0xFF);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount_);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
}

void Model::setInstances(const std::vector<glm::mat4>& matrices)
{
    instanceCount_ = static_cast<GLsizei>(matrices.size());
    if (!instanceVbo_) glGenBuffers(1, &instanceVbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4),
                 matrices.data(), GL_STATIC_DRAW);
    for (GLuint column = 0; column < 4; ++column)
    {
        GLuint location = 3 + column;
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
            reinterpret_cast<void*>(column * sizeof(glm::vec4)));
        glVertexAttribDivisor(location, 1);
    }
    glBindVertexArray(0);
}

void Model::drawInstanced(unsigned int objectID) const
{
    if (objectID > MaxObjectID) throw std::out_of_range("Instance group ID exceeds stencil buffer");
    if (!instanceCount_) return;
    glStencilFunc(GL_ALWAYS, objectID, 0xFF);
    glBindVertexArray(vao_);
    glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount_, instanceCount_);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
}
