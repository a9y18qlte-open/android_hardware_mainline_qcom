/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "AlarmStore.h"

#include <android-base/file.h>
#include <android-base/parseint.h>

#include <unistd.h>

#include <string>

std::optional<int64_t> LoadStoredAlarmMs() {
    std::string text;
    if (!android::base::ReadFileToString(kAlarmStorePath, &text)) {
        return std::nullopt;
    }
    int64_t value = 0;
    if (!android::base::ParseInt(text, &value)) {
        return std::nullopt;
    }
    return value;
}

bool StoreAlarmMs(int64_t alarm_wall_ms) {
    const std::string tmp = std::string(kAlarmStorePath) + ".tmp";
    if (!android::base::WriteStringToFile(std::to_string(alarm_wall_ms), tmp)) {
        return false;
    }
    return rename(tmp.c_str(), kAlarmStorePath) == 0;
}

void ClearStoredAlarm() {
    unlink(kAlarmStorePath);
}
