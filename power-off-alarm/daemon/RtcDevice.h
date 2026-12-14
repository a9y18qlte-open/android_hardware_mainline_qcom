/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <android-base/unique_fd.h>

#include <cstdint>
#include <optional>
#include <string>

// An RTC whose sysfs node has a wakealarm attribute, or /dev/rtc0.
std::optional<std::string> FindAlarmRtcDev();

class RtcDevice {
  public:
    static std::optional<RtcDevice> Open();

    std::optional<int64_t> ReadSeconds() const;
    // nullopt when no alarm is enabled. The value is RTC seconds.
    std::optional<int64_t> ReadAlarmSeconds() const;
    bool SetAlarmSeconds(int64_t rtc_seconds) const;
    bool ClearAlarm() const;

  private:
    explicit RtcDevice(android::base::unique_fd fd) : fd_(std::move(fd)) {}

    android::base::unique_fd fd_;
};
