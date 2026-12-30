///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_COMMUNICATION_EVENT_BUS_HPP
#define POLOS_COMMUNICATION_EVENT_BUS_HPP

#include "polos/communication/event.hpp"
#include "polos/communication/event_defer_options.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/polos_api.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

namespace polos::communication
{
template<class T>
concept polos_event = std::derived_from<std::remove_cvref_t<T>, base_event>;

/// Simple event bus for triggering subscriber functors for a specific event.
///
/// The subscriber functors should not hang.
/// The type of the functor shall always conform to the format of void(EventType&).
/// Helper functions for not manually triggering Instance of this class is created. When subscribing, unsubscribing, or
/// dispatching, the functions communication::Subscribe, communication::Unsubscribe, communication::Dispatch can be used
/// instead of using EventBus verbosely.
class POLOS_API event_bus
{
    using base_event_delegate = std::function<void(base_event&)>;
public:
    ~event_bus();

    event_bus(const event_bus&)            = delete;
    event_bus& operator=(const event_bus&) = delete;
    event_bus(event_bus&&)                 = delete;
    event_bus& operator=(event_bus&&)      = delete;

    ///
    /// @brief Get EventBus singleton
    ///
    /// @return Instance of EventBus
    static auto get() -> event_bus&;

    ///
    /// @brief Subscribe to the specific event in the engine. Return type needs to be kept in order to unsubscribe.
    ///
    /// @todo make return type std::expected
    /// @tparam EventType Type of event to subscribe to (should be deduced)
    /// @param tCallback Functor that will receive the event
    /// @return Specific EventBus subscriber id.
    template<polos_event EventType>
    auto subscribe(std::function<void(EventType&)> t_callback) -> std::int64_t;

    /// @brief Trigger an event dispatch to all subscribers of the specific event.
    /// @tparam EventType
    /// @tparam Args
    /// @param tArgs
    template<polos_event EventType, typename... Args>
    auto dispatch(event_defer_options t_defer, Args&&... t_args) -> std::size_t;

    /// @brief Dispatches all deferred events that were queued with EventDeferOptions::NextFrame.
    /// This should be called at the beginning of each frame.
    auto dispatch_deferred_events() -> void;
private:
    friend class event_bus_test_fixture;

    event_bus();

    // TODO(sorbatdev): Make a freelist so we can unsubscribe
    using callback_map = std::unordered_map<std::int64_t, std::vector<base_event_delegate>>;

    std::int64_t                             m_next_id{0};
    callback_map                             m_callbacks;
    std::vector<std::unique_ptr<base_event>> m_deferred_events;
};

template<polos_event EventType>
auto event_bus::subscribe(std::function<void(EventType&)> t_callback) -> std::int64_t
{
    LogTraceCtx(LOG_CTX_POLOS, "[EventBus::Subscribe]");

    std::int64_t const event_hash = EventType().hash();
    LogDebugCtx(LOG_CTX_POLOS, "Subscribing to: EventHash: {}, Name: {}", event_hash, EventType::name());

    // Give each subscriber of any event a unique id.
    auto const subscriber_id = m_next_id++;

    m_callbacks.insert({event_hash, std::vector<base_event_delegate>()});
    auto& event_queue = m_callbacks[event_hash];
    event_queue.push_back(*std::launder(reinterpret_cast<base_event_delegate*>(&t_callback)));// NOLINT

    return subscriber_id;
}

template<polos_event EventType, typename... Args>
auto event_bus::dispatch(event_defer_options const t_defer, Args&&... t_args) -> std::size_t
{
    auto const itr = m_callbacks.find(EventType().hash());
    if (itr == m_callbacks.end())
    {
        LogTraceCtx(LOG_CTX_POLOS, "[EventBus::Dispatch] No subscribers found for type {}", EventType::name());
        return 0U;
    }

    auto& subcribers_callbacks = itr->second;

    if (t_defer == event_defer_options::kImmediate)
    {
        EventType event{std::forward<Args>(t_args)...};

        for (auto& callback : subcribers_callbacks)
        {
            callback(event);
        }
    }
    else if (t_defer == event_defer_options::kNextFrame)
    {
        m_deferred_events.push_back(std::make_unique<EventType>(std::forward<Args>(t_args)...));
    }

    return subcribers_callbacks.size();
}

template<polos_event EventType>
auto subscribe(std::function<void(EventType&)> t_callback) -> std::int64_t
{
    return event_bus::get().subscribe(std::move(t_callback));
}

template<polos_event EventType, typename... Args>
auto dispatch_now(Args&&... t_args) -> std::size_t
{
    return event_bus::get().dispatch<EventType>(event_defer_options::kImmediate, std::forward<Args>(t_args)...);
}

template<polos_event EventType, typename... Args>
auto dispatch_defer(Args&&... t_args) -> std::size_t
{
    return event_bus::get().dispatch<EventType>(event_defer_options::kNextFrame, std::forward<Args>(t_args)...);
}

POLOS_API auto dispatch_deferred_events() -> void;

}// namespace polos::communication

#define PL_SUBSCRIBE_TO_EVENT_MEMBER_FN(EventType, MemberFn)                \
    polos::communication::subscribe<EventType>([this](EventType& t_event) { \
        MemberFn(t_event);                                                  \
    })

#endif// POLOS_COMMUNICATION_EVENT_BUS_HPP
