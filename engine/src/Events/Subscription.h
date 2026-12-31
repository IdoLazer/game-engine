#pragma once

#include <functional>
#include <memory>

namespace Engine
{

    /// RAII handle that automatically unsubscribes from an Event when destroyed.
    /// Move-only — cannot be copied, but can be transferred to a new owner.
    /// It may outlive its event: it then reads inactive, and unsubscribing does nothing.
    class Subscription
    {
    public:
        // --- Constructors & Destructors ---
        Subscription() = default;
        ~Subscription();

        // --- Move Semantics ---
        Subscription(Subscription &&other) noexcept;
        Subscription &operator=(Subscription &&other) noexcept;

        // --- Non-Copyable ---
        Subscription(const Subscription &) = delete;
        Subscription &operator=(const Subscription &) = delete;

        // --- Operations ---
        void Unsubscribe();

        // --- Accessors ---
        bool IsActive() const;

    private:
        explicit Subscription(std::weak_ptr<void> eventState, std::function<void()> unsubscriber);

        template <typename Signature>
        friend class EventSubscriber;

        std::weak_ptr<void> m_eventState;
        std::function<void()> m_unsubscribe; // called only while m_eventState is alive
    };

}
