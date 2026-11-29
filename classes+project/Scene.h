#pragma once

#include "Model.h"
#include "ShaderProgram.h"
#include "DrawableObject.h"
#include "Camera.h"
#include "Light.h"
#include "Texture2D.h"
#include "Cubemap.h"

#include <array>
#include <memory>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

class Scene
{
public:
    Scene();
    void update(float movementX, float movementY, float scaleChange, float time, float mouseX, float mouseY);
    void draw(float aspectRatio);
    void toggleFlashlight();
    void setFlashlightSoft(bool soft);
    
    bool setScene(int scene);
    bool screenToWorld(int x, int y, float depth, int width, int height, glm::vec3& position) const;
    bool addTreeAt(const glm::vec3& position);

    enum class MovingPointResult
    {
        Rejected,
        PointSelected,
        Created
    };
    MovingPointResult setMovingPoint(const glm::vec3& point);
    bool removePlacedObject(unsigned int id);
    bool supportsPlacement() const;
    bool beginPointDrag(int x, int y, int width, int height);
    void updatePointDrag(int x, int y, int width, int height);
    void endPointDrag();


private:
    static constexpr int SceneCount = 13;
    static constexpr int MoonLightIndex = 3;
    static constexpr int FlashlightIndex = 4;
    bool flashlightEnabled_ = true;
    void loadModels();
    void loadShaders();
    void createForest();
    void createSolarSystem();
    void loadTextures();

    void drawSkyDomeScene();
    void drawTriangleScene();
    void drawSphereScene();
    void drawForestScene();
    void drawLoginScene();
    void drawSolarSystemScene();
    void drawClockScene();
    void drawLightingScene();
    void drawTextureScene();
    void drawSkyboxScene();
    void drawCharactersScene();
    void drawClassroomScene();
    void drawTerrainScene();
    void updateClock();
    void updateForestLights();
    void applyLights(ShaderProgram& shader, const std::vector<Light>& lights);

    // Accept both float arrays and vectors; calculate the buffer size in one place.
    template <typename Vertices>
    void addModel(const std::string& name, const Vertices& vertices, int floatsPerVertex, int attributeOffset = 3)
    {
        models_.try_emplace(name, std::data(vertices), std::size(vertices) * sizeof(float), floatsPerVertex, attributeOffset);
    }

    // Shader file names without the shaders/ prefix or extensions.
    void addShader(const std::string& name, const std::string& vertexName, const std::string& fragmentName = "");

    // File names are relative to textures/, without extensions.
    // Without height: texture only. With height: OBJ model and its texture.
    void loadTextured(const std::string& name, const std::string& fileName, 
                        const std::string& extension = "png");

    void loadTextured(const std::string& name, const std::string& fileName, 
                        float height, const std::string& textureExtension = "png");

    void drawTexturedModel(const std::string& name, const glm::vec3& position, const glm::vec3& rotationDegrees, const glm::vec3& size,
                            const char* textureName = nullptr);

    void drawSkybox();
    void drawModel(const std::string& name);
    void drawModel(const std::string& name, ShaderProgram& shader,
                   const glm::mat4& modelMatrix);
    unsigned int allocateDrawID();
    unsigned int allocatePlacedID() const;
    void drawPlacedObjects();

    Camera camera_;

    std::vector<Light> lights_{ //max 10

        // BLUE
        Light{
            glm::vec3(0.0f),             // position
            glm::vec3(0.0f, 0.0f, 1.0f), // color
            2.0f,                        // intensity
            1.0f,                        // constant
            0.2f,                        // linear
            0.5f,                        // quadratic
            Light::Point                      
        },
        // RED
        Light{
            glm::vec3(0.0f),
            glm::vec3(1.0f, 0.0f, 0.0f),
            2.0f,
            1.0f,
            0.2f,
            0.5f,
            Light::Point
        },
        // WHITE
        Light{
            glm::vec3(0.0f),
            glm::vec3(1.0f, 1.0f, 1.0f),
            2.0f,
            1.0f,
            0.2f,
            0.5f,
            Light::Point
        },
        // MOON - directional light
        Light{
            glm::vec3(6.0f, 9.0f, -60.0f),   // position
            glm::vec3(0.35f, 0.45f, 0.8f),   // color
            2.0f,                            // intensity
            1.0f,                            // constant
            0.0f,                            // linear
            0.0f,                            // quadratic
            Light::Directional,              // lightType
            glm::vec3(0.0f, -1.0f, 0.0f)     // ray direction
        },
        // FLASHLIGHT 
        Light{
            glm::vec3(0.0f),                 // position
            glm::vec3(1.0f, 0.95f, 0.85f),  // color
            2.0f,                           // intensity
            1.0f,                           // constant
            0.09f,                          // linear
            0.032f,                         // quadratic
            Light::Spot,                     // lightType
            glm::vec3(0.0f, 0.0f, -1.0f),   // direction
            glm::cos(glm::radians(12.5f)),  // innerCutoff
            glm::cos(glm::radians(17.5f))   // outerCutoff
        },
    };

    std::unordered_map<std::string, Model> models_;
    std::unordered_map<std::string, ShaderProgram> shaders_;

    std::vector<DrawableObject> solarSystem_;

    enum class PlacedKind
    {
        Tree,
        MovingObject
    };

    struct PlacedObject
    {
        unsigned int id;
        int scene;
        PlacedKind kind;
        glm::vec3 start;
        float startTime;
        std::array<glm::vec3, 4> bezierPoints{};
    };

    std::vector<PlacedObject> placedObjects_;
    std::vector<glm::vec3> pendingMovingPoints_;
    int dragIndex_ = -1;
    unsigned int dragOwner_ = 0;
    float dragDepth_ = 0.0f;
    glm::vec3 dragOffset_{0.0f};
    // First unused ID after the fixed objects in each scene have been drawn.
    std::array<unsigned int, SceneCount> firstPlacedID_{};

    std::unique_ptr<Texture2D> woodTexture_;
    std::unique_ptr<Texture2D> grassTexture_;
    std::unique_ptr<Cubemap> skybox_;
    std::unordered_map<std::string, std::unique_ptr<Texture2D>> textures_;

    float angleY_ = 0.0f;
    float time_ = 0.0f;
    float scale_ = 1.0f;
    int currentScene_ = 1;
    unsigned int nextObjectID_ = 1;
    unsigned int nextDrawID_ = 1;
};
