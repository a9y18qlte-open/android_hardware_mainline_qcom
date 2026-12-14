/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "RtcSchedule.h"

std::optional<int64_t> RtcAlarmSeconds(int64_t alarm_wall_ms, int64_t now_wall_ms,
                                       int64_t rtc_now_s, int64_t advance_ms) {
    // The RTC is not the wall clock on every Qualcomm device. Apply the
    // wall-clock delta to whatever the RTC currently reads.
    const int64_t delta_ms = alarm_wall_ms - now_wall_ms - advance_ms;
    if (delta_ms <= 0) {
        return std::nullopt;
    }
    return rtc_now_s + delta_ms / 1000;
}

bool ChargerShouldRebootNow(int64_t alarm_s, int64_t rtc_now_s, int64_t uptime_s) {
    if (alarm_s > rtc_now_s) {
        return false;
    }
    // 60s is the user's alarm after the early RTC time. 10s is boot.
    // An alarm older than that, plus time already spent booting, was missed.
    constexpr int64_t kAlarmSlackS = 60;
    constexpr int64_t kBootSlackS = 10;
    return alarm_s + kAlarmSlackS >= rtc_now_s + uptime_s + kBootSlackS;
}
