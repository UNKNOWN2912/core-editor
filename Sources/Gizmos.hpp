#pragma once
#include "Core/Application.hpp"
#include "EntityComponentSystem/EntityComponentSystem.hpp"
#include "Maths/Ray.hpp"
#include "Renderer/DebugRenderer.hpp"

class Gizmos
{
public:
    Gizmos() = default;
    Gizmos(const Gizmos &) = default;
    Gizmos(Gizmos &&) = delete;
    Gizmos &operator=(const Gizmos &) = default;
    Gizmos &operator=(Gizmos &&) = delete;
    Gizmos(Entity entity, uint32_t typeId = typeid(Gizmos).hash_code()) : mEntity(entity), mTypeId(typeId) {}
    ~Gizmos() = default;

    virtual void Render() {}
    void SetEntity(Entity entity)
    {
        mEntity = entity;
    }
    const Entity &GetEntity() const
    {
        return mEntity;
    }
    Entity &GetEntity()
    {
        return mEntity;
    }

    uint32_t GetTypeId()
    {
        return mTypeId;
    }

    virtual bool IsGizmosActive()
    {
        return false;
    }

    void SetMouse(const glm::vec3 &mouseWorldPos, Mouse &mouse)
    {
        mMouseWorldPos = mouseWorldPos;
        mMouse = mouse;
    }

protected:
    DebugRenderer &GetDebugRenderer()
    {
        return Application::GetInstance()->GetDebugRenderer();
    }

    const Mouse &GetMouse() const
    {
        return Application::GetInstance()->GetMouse();
    }

    Mouse &GetMouse()
    {
        return Application::GetInstance()->GetMouse();
    }

    const glm::vec3 &GetMouseWorldPos() const
    {
        return mMouseWorldPos;
    }

private:
    glm::vec3 mMouseWorldPos;
    Mouse mMouse;
    Entity mEntity;
    uint32_t mTypeId;
};

class HiddenGizmos : public Gizmos
{
public:
    void Render() override
    {
    }
};

enum class TransformAxisType
{
    None = 0,
    X,
    Y,
    Z
};

struct TransformAxis
{
    glm::vec3 min = glm::vec3(0), max = glm::vec3(0);
    glm::vec3 direction = glm::vec3(0);
    TransformAxisType type = TransformAxisType::None;
};

class TransformGizmos : public Gizmos
{
public:
    TransformGizmos(Entity entity) : Gizmos(entity, typeid(TransformGizmos).hash_code())
    {
        mAxis[0].type = TransformAxisType::X;
        mAxis[1].type = TransformAxisType::Y;
        mAxis[2].type = TransformAxisType::Z;

        mAxis[0].direction = glm::vec3(1, 0, 0);
        mAxis[1].direction = glm::vec3(0, 1, 0);
        mAxis[2].direction = glm::vec3(0, 0, 1);
    }
    void Render() override
    {
        if (!GetEntity().IsValid())
            return;

        glm::vec3 &position = GetEntity().GetComponent<Transform>().position;

        for (uint32_t i = 0; i < 3; i++)
        {
            mAxis[i].min = position - mBoundSize;
            mAxis[i].max = position + mAxis[i].direction + mBoundSize;
        }

        DebugRenderer &debugRenderer = GetDebugRenderer();
        debugRenderer.DrawLine(position, position + mAxis[0].direction, glm::vec4(1, 0, 0, 1), true);
        debugRenderer.DrawLine(position, position + mAxis[1].direction, glm::vec4(0, 1, 0, 1), true);
        debugRenderer.DrawLine(position, position + mAxis[2].direction, glm::vec4(0, 0, 1, 1), true);

        debugRenderer.DrawCuboid(mAxis[0].min, mAxis[0].max, glm::vec4(1, 0, 0, 1), true);
        debugRenderer.DrawCuboid(mAxis[1].min, mAxis[1].max, glm::vec4(0, 1, 0, 1), true);
        debugRenderer.DrawCuboid(mAxis[2].min, mAxis[2].max, glm::vec4(0, 0, 1, 1), true);

        glm::vec3 worldPos = GetMouseWorldPos();
        Mouse &mouse = GetMouse();

        if (mouse.IsClicked(MouseButton::Left, true))
        {
            Ray ray;
            ray.origin = GetEntity().GetParentScene().GetCamera().GetPosition();
            ray.direction = worldPos - ray.origin;

            float tmin = FLT_MAX;
            for (int i = 0; i < 3; i++)
            {
                float t = ray.AABBIntersection(mAxis[i].min, mAxis[i].max);
                if (t > 0.f && t < tmin)
                {
                    tmin = t;
                    mSelectedAxis = mAxis[i].type;
                }
            }

            LOG("Selected axis: {}", (uint32_t)mSelectedAxis);
        }
    }

private:
    glm::vec3 mBoundSize = glm::vec3(0.1f);
    TransformAxisType mSelectedAxis = TransformAxisType::None;
    TransformAxis mAxis[3];
};

class RotationGizmos : public Gizmos
{
public:
    RotationGizmos(Entity entity) : Gizmos(entity, typeid(RotationGizmos).hash_code()) {}
    void Render() override
    {
    }
};

class ScaleGizmos : public Gizmos
{
public:
    ScaleGizmos(Entity entity) : Gizmos(entity, typeid(ScaleGizmos).hash_code()) {}
    void Render() override
    {
    }
};