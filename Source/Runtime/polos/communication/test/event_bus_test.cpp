///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/end_frame.hpp"
#include "polos/core/events/engine_update.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace polos::communication
{
class event_bus_test_fixture : public ::testing::Test
{
protected:
    void SetUp() override
    {
        reset_event_bus_();
    }

    void TearDown() override
    {
        reset_event_bus_();
    }

    static constexpr float kExpectedDeltaTime{44.0F};
private:
    static auto reset_event_bus_() -> void
    {
        auto& event_bus = event_bus::get();
        event_bus.m_callbacks.clear();
        event_bus.m_deferred_events.clear();
    }
};

TEST_F(event_bus_test_fixture, SubscribeToEventTest)
{
    float received_delta_time{0.0F};

    auto subscriber = [&received_delta_time](polos::core::engine_update& t_event) {
        received_delta_time = t_event.delta_time;
    };

    polos::communication::subscribe<polos::core::engine_update>(subscriber);
    polos::communication::dispatch_now<polos::core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(received_delta_time, kExpectedDeltaTime);
}

TEST_F(event_bus_test_fixture, SubscribeMultipleTimes)
{
    float first_delta_time{0.0F};
    float second_delta_time{0.0F};

    auto first_subscriber = [&first_delta_time](polos::core::engine_update& t_event) {
        first_delta_time = t_event.delta_time;
    };

    auto second_subscriber = [&second_delta_time](polos::core::engine_update& t_event) {
        second_delta_time = t_event.delta_time;
    };

    polos::communication::subscribe<polos::core::engine_update>(first_subscriber);
    polos::communication::subscribe<polos::core::engine_update>(second_subscriber);
    polos::communication::dispatch_now<polos::core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(first_delta_time, kExpectedDeltaTime);
    EXPECT_EQ(second_delta_time, kExpectedDeltaTime);
}

TEST_F(event_bus_test_fixture, DispatchWithoutSubscribers)
{
    std::size_t const total_dispatched = polos::communication::dispatch_now<polos::core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(total_dispatched, 0U);
}

TEST_F(event_bus_test_fixture, DispatchDeferredEvent)
{
    float received_delta_time{0.0F};

    auto subscriber = [&received_delta_time](polos::core::engine_update& t_event) {
        received_delta_time = t_event.delta_time;
    };

    polos::communication::subscribe<polos::core::engine_update>(subscriber);
    polos::communication::dispatch_defer<polos::core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(received_delta_time, 0.0F);

    polos::communication::dispatch_deferred_events();

    EXPECT_EQ(received_delta_time, kExpectedDeltaTime);
}

TEST_F(event_bus_test_fixture, DispatchMultipleDeferredEvents)
{
    float first_delta_time{0.0F};
    float second_delta_time{0.0F};

    auto first_subscriber = [&first_delta_time](polos::core::engine_update& t_event) {
        first_delta_time = t_event.delta_time;
    };

    auto second_subscriber = [&second_delta_time](polos::core::engine_update& t_event) {
        second_delta_time = t_event.delta_time;
    };

    polos::communication::subscribe<polos::core::engine_update>(first_subscriber);
    polos::communication::subscribe<polos::core::engine_update>(second_subscriber);
    polos::communication::dispatch_defer<polos::core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(first_delta_time, 0.0F);
    EXPECT_EQ(second_delta_time, 0.0F);

    polos::communication::dispatch_deferred_events();

    EXPECT_EQ(first_delta_time, kExpectedDeltaTime);
    EXPECT_EQ(second_delta_time, kExpectedDeltaTime);
}

TEST_F(event_bus_test_fixture, ImmediateDispatchReportsSubscribersAndSharesEventChanges)
{
    std::vector<float> observed_delta_times;
    auto const         first_subscriber  = subscribe<core::engine_update>([&](core::engine_update& t_event) {
        observed_delta_times.push_back(t_event.delta_time);
        t_event.delta_time += 2.0F;
    });
    auto const         second_subscriber = subscribe<core::engine_update>([&](core::engine_update& t_event) {
        observed_delta_times.push_back(t_event.delta_time);
    });

    auto const dispatched = dispatch_now<core::engine_update>(4.0F);

    std::vector<float> const expected_delta_times{4.0F, 6.0F};
    EXPECT_NE(first_subscriber, second_subscriber);
    EXPECT_EQ(dispatched, 2U);
    EXPECT_EQ(observed_delta_times, expected_delta_times);
}

TEST_F(event_bus_test_fixture, DispatchOnlyNotifiesSubscribersOfTheMatchingEventType)
{
    unsigned engine_updates{0U};
    unsigned frame_ends{0U};
    subscribe<core::engine_update>([&](core::engine_update&) {
        ++engine_updates;
    });
    subscribe<core::end_frame>([&](core::end_frame&) {
        ++frame_ends;
    });

    auto const dispatched_updates = dispatch_now<core::engine_update>(kExpectedDeltaTime);

    EXPECT_EQ(dispatched_updates, 1U);
    EXPECT_EQ(engine_updates, 1U);
    EXPECT_EQ(frame_ends, 0U);

    auto const dispatched_frame_ends = dispatch_now<core::end_frame>();

    EXPECT_EQ(dispatched_frame_ends, 1U);
    EXPECT_EQ(engine_updates, 1U);
    EXPECT_EQ(frame_ends, 1U);
}

TEST_F(event_bus_test_fixture, DeferredEventsRetainInsertionOrderAndAreNotReplayed)
{
    std::vector<float> received_delta_times;
    subscribe<core::engine_update>([&](core::engine_update& t_event) {
        received_delta_times.push_back(t_event.delta_time);
    });

    for (auto const delta_time : {1.0F, 2.0F, 3.0F})
    {
        SCOPED_TRACE(delta_time);
        EXPECT_EQ(dispatch_defer<core::engine_update>(delta_time), 1U);
    }

    EXPECT_TRUE(received_delta_times.empty());

    dispatch_deferred_events();

    std::vector<float> const expected_delta_times{1.0F, 2.0F, 3.0F};
    EXPECT_EQ(received_delta_times, expected_delta_times);

    dispatch_deferred_events();

    EXPECT_EQ(received_delta_times, expected_delta_times);
}

TEST_F(event_bus_test_fixture, ImmediateDispatchDoesNotFlushDeferredEvents)
{
    std::vector<float> received_delta_times;
    subscribe<core::engine_update>([&](core::engine_update& t_event) {
        received_delta_times.push_back(t_event.delta_time);
    });
    dispatch_defer<core::engine_update>(1.0F);

    dispatch_now<core::engine_update>(2.0F);

    std::vector<float> const expected_before_drain{2.0F};
    EXPECT_EQ(received_delta_times, expected_before_drain);

    dispatch_deferred_events();

    std::vector<float> const expected_after_drain{2.0F, 1.0F};
    EXPECT_EQ(received_delta_times, expected_after_drain);
}

TEST_F(event_bus_test_fixture, DeferredDispatchWithoutSubscribersReportsZero)
{
    auto const dispatched = dispatch_defer<core::engine_update>(kExpectedDeltaTime);
    dispatch_deferred_events();

    EXPECT_EQ(dispatched, 0U);
    EXPECT_EQ(dispatch_now<core::engine_update>(kExpectedDeltaTime), 0U);
}

}// namespace polos::communication
