/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "Daemon.h"

#define LOG_TAG "QcomPowerOffAlarm"
#include <android-base/logging.h>

#include <string_view>

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "wait") {
        // Charger mode has no logd. KernelLogger writes the fd init opened
        // with `file /dev/kmsg w`.
        android::base::InitLogging(argv, android::base::KernelLogger);
    } else {
        android::base::InitLogging(argv);
    }
    if (argc != 2) {
        LOG(ERROR) << "usage: poweroffalarm serve|wait";
        return 1;
    }
    const std::string_view cmd = argv[1];
    if (cmd == "serve") return Serve();
    if (cmd == "wait") return WaitForChargerAlarm();
    LOG(ERROR) << "unknown command " << cmd;
    return 1;
}
