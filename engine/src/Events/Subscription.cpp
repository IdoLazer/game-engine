#include "Subscription.h"

namespace Engine
{

// --- Constructors & Destructors ---

    Subscription::Subscription(std::weak_ptr<void> eventState, std::function<void()> unsubscriber)
        : m_eventState(std::move(eventState)), m_unsubscribe(std::move(unsubscriber))
    {
    }

    Subscription::~Subscription()
    {
        Unsubscribe();
    }

// --- Move Semantics ---

    Subscription::Subscription(Subscription &&other) noexcept
        : m_eventState(std::move(other.m_eventState)), m_unsubscribe(std::move(other.m_unsubscribe))
    {
        other.m_unsubscribe = nullptr;
    }

    Subscription &Subscription::operator=(Subscription &&other) noexcept
    {
        if (this != &other)
        {
            Unsubscribe();

            m_eventState = std::move(other.m_eventState);
            m_unsubscribe = std::move(other.m_unsubscribe);
            other.m_unsubscribe = nullptr;
        }
        return *this;
    }

// --- Operations ---

    void Subscription::Unsubscribe()
    {
        if (auto eventState = m_eventState.lock())
        {
            m_unsubscribe();
        }

        m_eventState.reset();
        m_unsubscribe = nullptr;
    }

// --- Accessors ---

    bool Subscription::IsActive() const
    {
        return !m_eventState.expired();
    }

}
