/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstdint>
#include <optional>

// Seconds to write into the RTC, counted on the RTC's own clock.
// nullopt when the alarm is inside the advance window, so a late set does
// not replace an earlier one.
std::optional<int64_t> RtcAlarmSeconds(int64_t alarm_wall_ms, int64_t now_wall_ms,
                                       int64_t rtc_now_s, int64_t advance_ms);

// True when a charger-mode boot should reboot into Android now.
// A stale alarm from a previous boot is not a reason to reboot.
bool ChargerShouldRebootNow(int64_t alarm_s, int64_t rtc_now_s, int64_t uptime_s);
