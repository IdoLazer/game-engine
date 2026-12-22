#pragma once

#include <memory>
#include <string>
#include "../Math/Vec2.h"
#include "../Graphics/Color.h"
#include "../Types/TypeRegistrationMacros.h"

namespace Engine
{
    class Scene;

    // Base class for all game world entities.
    // Represents something in the game world with position, size, and behavior.
    class Entity
    {
        friend class Scene;
        template <typename T>
        friend class EntityHandle;
        DECLARE_TYPE_NO_BASE(Entity)

    // --- Fields ---
    protected:
        std::string m_name;
        Vec2 m_worldPosition{};
        Vec2 m_worldSize{};
        Color m_color{};

    // --- Constructors & Destructors ---
    public:
        Entity() = default;
        virtual ~Entity() = default;
        // A copy would share the lifetime token, so handles to the original wouldn't read empty once it's destroyed.
        Entity(const Entity &) = delete;
        Entity &operator=(const Entity &) = delete;

    // --- Lifecycle ---
    public:
        virtual void Initialize();
        virtual void Update(float deltaTime);
        virtual void Render() const;

    protected:
        // The scene calls this just before it deletes the entity.
        virtual void OnDestroy();

    // --- Accessors ---
    public:
        const std::string &GetName() const { return m_name; }
        Vec2 GetWorldPosition() const;
        Vec2 GetWorldSize() const;
        Color GetColor() const;
        bool IsInitialized() const;
        void SetWorldPosition(const Vec2 &position);
        void SetWorldSize(const Vec2 &size);
        void SetColor(const Color &color);

    // --- Internal ---
    protected:
        Scene *GetScene() const;

    private:
        struct LifetimeToken {};

        void SetScene(Scene *scene);
        Scene *m_scene{nullptr};
        bool m_initialized{false};
        bool m_pendingDestroy{false};
        // Handles watch this token; the scene releases it when it destroys the entity.
        std::shared_ptr<LifetimeToken> m_lifetimeToken{std::make_shared<LifetimeToken>()};
    };
}