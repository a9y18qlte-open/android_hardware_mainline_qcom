/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstdint>
#include <optional>

// Wall-clock milliseconds of the alarm currently programmed, so cancel can
// tell that time from a different one. The RTC itself is the alarm.
constexpr char kAlarmStorePath[] = "/data/vendor/qcom_poweroffalarm/alarm_ms";

std::optional<int64_t> LoadStoredAlarmMs();
bool StoreAlarmMs(int64_t alarm_wall_ms);
void ClearStoredAlarm();
