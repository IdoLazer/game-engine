#pragma once

#include <memory>
#include "Entity.h"

namespace Engine
{
    // Refers to an entity without owning it, and reads empty once the scene destroys that entity.
    // T can be any class the entity derives from, such as an interface.
    template <typename T>
    class EntityHandle
    {
    public:
        // --- Constructors & Destructors ---
        EntityHandle() = default;

        // Empty if the entity is null, already destroyed, or not a T.
        explicit EntityHandle(Entity *entity)
        {
            T *target = dynamic_cast<T *>(entity);
            if (!target || !entity->m_lifetimeToken)
                return;

            m_target = target;
            m_lifetimeToken = entity->m_lifetimeToken;
        }

        // --- Accessors ---
        T *Get() const { return m_lifetimeToken.expired() ? nullptr : m_target; }
        explicit operator bool() const { return Get() != nullptr; }

        // --- Comparison ---

        // True for handles to the same entity, even once it's gone.
        bool operator==(const EntityHandle &other) const
        {
            return !m_lifetimeToken.owner_before(other.m_lifetimeToken) &&
                   !other.m_lifetimeToken.owner_before(m_lifetimeToken);
        }

    private:
        // --- Fields ---
        T *m_target{nullptr};
        std::weak_ptr<Entity::LifetimeToken> m_lifetimeToken;
    };
}
