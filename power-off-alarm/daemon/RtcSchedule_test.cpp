/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "RtcSchedule.h"

#include <gtest/gtest.h>

namespace {

TEST(RtcSchedule, AppliesWallDeltaOnTheRtcClock) {
    // 10 minutes ahead, 90s advance, RTC sitting at 1000.
    auto seconds = RtcAlarmSeconds(600000, 0, 1000, 90000);
    ASSERT_TRUE(seconds.has_value());
    EXPECT_EQ(1510, *seconds);
}

TEST(RtcSchedule, RejectsAlarmInsideTheAdvanceWindow) {
    EXPECT_FALSE(RtcAlarmSeconds(90000, 0, 1000, 90000).has_value());
    EXPECT_FALSE(RtcAlarmSeconds(30000, 0, 1000, 90000).has_value());
}

TEST(RtcSchedule, ChargerRebootsOnlyForADueAlarm) {
    EXPECT_FALSE(ChargerShouldRebootNow(200, 100, 5));
    EXPECT_TRUE(ChargerShouldRebootNow(100, 100, 5));
    EXPECT_FALSE(ChargerShouldRebootNow(0, 10000, 10000));
}

}  // namespace
