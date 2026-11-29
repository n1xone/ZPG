#pragma once

#include <glm/trigonometric.hpp>
#include "ShaderProgram.h"
#include <glm/glm.hpp>
#include <string>

class Light
{
public:
    // Keep the same limit as MAX_LIGHTS in Ground.frag, Tree.frag and Bush.frag.
    static const int MAX_LIGHTS = 10;

    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;

    float constant = 1.0f;  //
    float linear = 0.0f;    //for my  light attenuation
    float quadratic = 0.0f; //

    enum LightType
    {
        Point,
        Directional,
        Spot
    };
    LightType lightType = Point;
    glm::vec3 direction{0.0f, -1.0f, 0.0f};

    float innerCutoff = glm::cos(glm::radians(12.5f)); //max light angle 
    float outerCutoff = glm::cos(glm::radians(17.5f)); //no light outside this angle 

    // Send this light to the shader's lights[index] uniform struct.
    void apply(ShaderProgram& shader, int index) const
    {
        const std::string prefix = "lights[" + std::to_string(index) + "].";
        shader.setUniform((prefix + "position").c_str(), position.x, position.y, position.z);
        shader.setUniform((prefix + "color").c_str(), color.x, color.y, color.z);
        shader.setUniform((prefix + "intensity").c_str(), intensity);
        shader.setUniform((prefix + "constant").c_str(), constant);
        shader.setUniform((prefix + "linear").c_str(), linear);
        shader.setUniform((prefix + "quadratic").c_str(), quadratic);
        shader.setUniform((prefix + "type").c_str(), static_cast<int>(lightType));
        shader.setUniform((prefix + "direction").c_str(), direction.x, direction.y, direction.z);
        shader.setUniform((prefix + "innerCutoff").c_str(),innerCutoff);
        shader.setUniform((prefix + "outerCutoff").c_str(),outerCutoff);
    }
};
