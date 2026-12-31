#pragma once

#include "Subscription.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

namespace Engine
{

    template <typename Signature>
    class EventSubscriber;

    /// EventSubscriber is the read-only side of an Event. External code can
    /// subscribe to it but cannot raise notifications. The owning class holds
    /// the full Event<void(Args...)> and exposes EventSubscriber<void(Args...)>& publicly.
    /// The signature's parameter names say what each value means: void(Vec2 screenPosition).
    template <typename... Args>
    class EventSubscriber<void(Args...)>
    {
    public:
        // --- Constructors & Destructors ---
        EventSubscriber() = default;
        ~EventSubscriber() = default;

        // Non-copyable, non-movable
        EventSubscriber(const EventSubscriber &) = delete;
        EventSubscriber &operator=(const EventSubscriber &) = delete;
        EventSubscriber(EventSubscriber &&) = delete;
        EventSubscriber &operator=(EventSubscriber &&) = delete;

        // --- Subscription ---

        /// Subscribe with a callable (lambda, std::function, free function).
        Subscription Subscribe(std::function<void(const Args &...)> handler)
        {
            std::size_t id = m_nextId++;
            m_state->handlers.push_back({id, std::move(handler)});

            State *state = m_state.get();
            return Subscription(m_state, [state, id]() { state->RemoveHandler(id); });
        }

        /// Subscribe with a member function pointer.
        template <typename TInstance>
        Subscription Subscribe(TInstance *instance, void (TInstance::*method)(const Args &...))
        {
            return Subscribe([instance, method](const Args &...args)
                             { (instance->*method)(args...); });
        }

        // --- Accessors ---
        std::size_t GetSubscriberCount() const { return m_state->handlers.size(); }

    protected:
        // --- Notification (accessible to Event<void(Args...)>) ---

        void NotifySubscribers(const Args &...args)
        {
            m_state->isNotifying = true;

            for (auto &entry : m_state->handlers)
            {
                entry.handler(args...);
            }

            m_state->isNotifying = false;

            // Process any unsubscriptions that happened during notification
            for (auto id : m_state->pendingRemovals)
            {
                m_state->RemoveHandlerImmediate(id);
            }
            m_state->pendingRemovals.clear();
        }

    private:
        // --- Types ---
        struct HandlerEntry
        {
            std::size_t id;
            std::function<void(const Args &...)> handler;
        };

        // Shared with subscriptions, which watch it to tell whether the event still exists.
        struct State
        {
            std::vector<HandlerEntry> handlers;
            bool isNotifying = false;
            std::vector<std::size_t> pendingRemovals;

            void RemoveHandler(std::size_t id)
            {
                if (isNotifying)
                {
                    pendingRemovals.push_back(id);
                }
                else
                {
                    RemoveHandlerImmediate(id);
                }
            }

            void RemoveHandlerImmediate(std::size_t id)
            {
                std::erase_if(handlers, [id](const HandlerEntry &entry)
                              { return entry.id == id; });
            }
        };

        // --- Fields ---
        std::shared_ptr<State> m_state = std::make_shared<State>();
        std::size_t m_nextId = 0;
    };

    template <typename Signature>
    class Event;

    /// Event is the full interface — adds Notify() on top of EventSubscriber.
    /// The owning class holds Event<void(Args...)> privately and exposes
    /// EventSubscriber<void(Args...)>& through a public accessor.
    template <typename... Args>
    class Event<void(Args...)> : public EventSubscriber<void(Args...)>
    {
    public:
        /// Notify all subscribers with the given arguments.
        void Notify(const Args &...args)
        {
            this->NotifySubscribers(args...);
        }
    };

}
