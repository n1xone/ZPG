#include "Scene.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace
{
constexpr float ControlPointScale = 0.08f;
constexpr float ControlPointPickRadius = 34.0f;

glm::vec3 evaluateCubicBezier(const std::array<glm::vec3, 4>& points, float t)
{
    const glm::mat4 A(
        glm::vec4(-1.0f, 3.0f, -3.0f, 1.0f),
        glm::vec4(3.0f, -6.0f, 3.0f, 0.0f),
        glm::vec4(-3.0f, 3.0f, 0.0f, 0.0f),
        glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)
    );
    const glm::mat4x3 B(points[0], points[1], points[2], points[3]);
    const glm::vec4 parameters(t * t * t, t * t, t, 1.0f);
    return parameters * A * glm::transpose(B);
}
}

bool Scene::screenToWorld(int x, int y, float depth, int width, int height,glm::vec3& position) const
{
    if (width <= 0 || height <= 0 || x < 0 || x >= width || y < 0 || y >= height ||
        !std::isfinite(depth) || depth < 0.0f || depth >= 1.0f)
        return false;

    glm::vec4 viewport(0, 0, width, height);

    position = glm::unProject(glm::vec3(x + 0.5f, y + 0.5f, depth), 
                              camera_.getViewMatrix(),
                              camera_.getProjectionMatrix(), 
                              viewport
                            );
                              

    return std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z);
}

bool Scene::supportsPlacement() const
{
    return currentScene_ == 3 || currentScene_ == 11 || currentScene_ == 12|| currentScene_ == 10;
}

unsigned int Scene::allocatePlacedID() const
{
    if (!supportsPlacement() || firstPlacedID_[currentScene_] == 0)
        return 0;

    // Reuse deleted IDs, keeping fixed scene objects' IDs unchanged.
    for (unsigned int id = Model::MaxObjectID; id >= firstPlacedID_[currentScene_]; --id)
    {
        const auto used = std::find_if(
            placedObjects_.begin(), placedObjects_.end(), [&](const PlacedObject& object)
            { return object.scene == currentScene_ && object.id == id; });
        if (used == placedObjects_.end())
            return id;
    }
    return 0;
}

bool Scene::addTreeAt(const glm::vec3& position)
{
    const unsigned int id = allocatePlacedID();
    if (id == 0)
        return false;

    placedObjects_.push_back({id, currentScene_, PlacedKind::Tree, position, time_});
    return true;
}

Scene::MovingPointResult Scene::setMovingPoint(const glm::vec3& point)
{
    if (!supportsPlacement())
        return MovingPointResult::Rejected;

    if (allocatePlacedID() == 0)
        return MovingPointResult::Rejected;

    // Save the control point
    pendingMovingPoints_.push_back(point);

    // Wait until we have 4 points
    if (pendingMovingPoints_.size() < 4)
        return MovingPointResult::PointSelected;

    unsigned int id = allocatePlacedID();

    // Create moving object
    PlacedObject object{
        id,
        currentScene_,
        PlacedKind::MovingObject,
        pendingMovingPoints_[0],
        time_
    };

    // Save all four Bezier control points
    for (int i = 0; i < 4; i++)
    {
        object.bezierPoints[i] = pendingMovingPoints_[i];
    }

    placedObjects_.push_back(object);

    pendingMovingPoints_.clear();

    return MovingPointResult::Created;
}

bool Scene::removePlacedObject(unsigned int id)
{
    const auto object =
        std::find_if(placedObjects_.begin(), placedObjects_.end(), [&](const PlacedObject& item)
                     { return item.scene == currentScene_ && item.id == id; });

    if (object == placedObjects_.end()) 
        return false;

    if (dragOwner_ == id)
        endPointDrag();

    placedObjects_.erase(object);
    return true;
}

void Scene::drawPlacedObjects()
{
    if (!supportsPlacement())
        return;

    Light sunlight{
        glm::vec3(0.0f),                // position (unused)
        glm::vec3(1.0f, 0.95f, 0.85f), // color
        1.2f,                          // intensity
        1.0f,                          // constant
        0.0f,                          // linear
        0.0f,                          // quadratic
        Light::Directional,            // type
        glm::vec3(0.4f, -1.0f, -0.5f)  // direction
    };
    auto& treeShader = shaders_.at("treeShader");
    if (currentScene_ != 3)
    {
        treeShader.setUniform("lightCount", 1);
        sunlight.apply(treeShader, 0);
    }

    // Draw markers from both the points currently being entered and completed curves.
    auto drawControlPoint = [&](const glm::vec3& point, unsigned int id)
    {
        glm::mat4 matrix = glm::translate(glm::mat4(1.0f), point);
        matrix = glm::scale(matrix, glm::vec3(ControlPointScale));
        auto& shader = shaders_.at("basic");
        shader.setUniform("modelMatrix", matrix);
        shader.setUniform("fragmentColor", 1.0f, 1.0f, 1.0f);
        shader.use();
        models_.at("sphere").draw(id);
        ShaderProgram::unuse();
    };

    for (const auto& point : pendingMovingPoints_) //4 bezier points with id 0
        drawControlPoint(point, 0);

    for (const auto& object : placedObjects_)  //4 points with id of the object
        if (object.scene == currentScene_ && object.kind == PlacedKind::MovingObject)
            for (const auto& point : object.bezierPoints)
                drawControlPoint(point, object.id);

    for (const auto& object : placedObjects_)
    {
        if (object.scene != currentScene_)
            continue;

        const bool moving = object.kind == PlacedKind::MovingObject;
        glm::vec3 position = object.start;
        
        if (moving)
        {
            // Time parameter from 0 to 1 and back
            const float elapsed = std::max(0.0f, time_ - object.startTime);
            const float phase = std::fmod(elapsed * 0.4f, 2.0f);
            const float t = phase <= 1.0f ? phase : 2.0f - phase;

            position = evaluateCubicBezier(object.bezierPoints, t);

            // Lift object slightly above the surface
            position.y += 0.20f;
        }


        auto matrix = glm::translate(glm::mat4(1.0f), position);
        matrix = glm::scale(matrix, glm::vec3(moving ? 0.14f : 0.26f));
        auto& shader = moving ? shaders_.at("basic") : treeShader;
        shader.setUniform("modelMatrix", matrix); 

        if (moving)
            shader.setUniform("fragmentColor", 1.0f, 1.0f, 1.0f);

        shader.use();
        models_.at(moving ? "alien" : "tree").draw(object.id);
        ShaderProgram::unuse();
    }
}
void Scene::toggleFlashlight()
{
    auto& flashlight = lights_[FlashlightIndex];
    flashlight.innerCutoff = glm::cos(glm::radians(12.5f));
    flashlight.outerCutoff = glm::cos(glm::radians(17.5f)); //default values for flashlight (with restart)
    flashlightEnabled_ = !flashlightEnabled_;
}

void Scene::setFlashlightSoft(bool soft)
{
    auto& flashlight = lights_[FlashlightIndex];
    // Equal cutoffs select a hard edge in the lighting shaders.
    flashlight.innerCutoff = glm::cos(glm::radians(soft ? 20.0f : 17.5f));
    flashlight.outerCutoff = glm::cos(glm::radians(soft ? 30.0f : 17.5f));
}

// Drag in a plane parallel to the screen, preserving the initial cursor offset.
bool Scene::beginPointDrag(int x, int y, int width, int height)
{
    if (!supportsPlacement() || width <= 0 || height <= 0)
        return false;
    endPointDrag();
    float best = ControlPointPickRadius * ControlPointPickRadius;
    auto consider = [&](const glm::vec3& point, unsigned int owner, int index)
    {
        glm::vec3 screen = glm::project(point, camera_.getViewMatrix(),
            camera_.getProjectionMatrix(), glm::vec4(0, 0, width, height));
        float dx = screen.x - (x + 0.5f), dy = screen.y - (y + 0.5f);
        float distance = dx * dx + dy * dy;
        if (screen.z >= 0 && screen.z < 1 && distance < best)
        {
            glm::vec3 cursor;
            if (!screenToWorld(x, y, screen.z, width, height, cursor)) return;
            best = distance;
            dragIndex_ = index;
            dragOwner_ = owner;
            dragDepth_ = screen.z;
            dragOffset_ = point - cursor;
        }
    };
    for (int i = 0; i < static_cast<int>(pendingMovingPoints_.size()); ++i)
        consider(pendingMovingPoints_[i], 0, i);
    for (const auto& object : placedObjects_)
        if (object.scene == currentScene_ && object.kind == PlacedKind::MovingObject)
            for (int i = 0; i < 4; ++i)
                consider(object.bezierPoints[i], object.id, i);
    return dragIndex_ >= 0;
}

void Scene::updatePointDrag(int x, int y, int width, int height)
{
    if (dragIndex_ < 0)
        return;

    glm::vec3* point = nullptr;
    if (dragOwner_ == 0)
    {
        if (dragIndex_ < static_cast<int>(pendingMovingPoints_.size()))
            point = &pendingMovingPoints_[dragIndex_];
    }
    else
    {
        for (auto& object : placedObjects_)
        {
            if (object.scene == currentScene_ && object.id == dragOwner_ &&
                object.kind == PlacedKind::MovingObject)
            {
                if (dragIndex_ < static_cast<int>(object.bezierPoints.size()))
                    point = &object.bezierPoints[dragIndex_];
                break;
            }
        }
    }
    if (!point)
    {
        endPointDrag();
        return;
    }

    glm::vec3 position;
    if (screenToWorld(x, y, dragDepth_, width, height, position))
        *point = position + dragOffset_;
}

void Scene::endPointDrag()
{
    dragIndex_ = -1;
    dragOwner_ = 0;
}
