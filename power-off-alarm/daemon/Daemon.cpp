/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "AlarmStore.h"
#include "RtcDevice.h"
#include "RtcSchedule.h"

#define LOG_TAG "QcomPowerOffAlarm"
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/properties.h>
#include <cutils/sockets.h>

#include <poll.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#include <string>
#include <string_view>

namespace {

constexpr char kSocketName[] = "poweroffalarm";
constexpr char kAdvanceProp[] = "vendor.alarm.advance_ms";

int64_t AdvanceMs() {
    const int value = android::base::GetIntProperty(kAdvanceProp, 90000);
    return value < 0 ? 0 : value;
}

int64_t WallNowMs() {
    struct timespec ts = {};
    clock_gettime(CLOCK_REALTIME, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
}

int64_t UptimeS() {
    struct timespec ts = {};
    clock_gettime(CLOCK_BOOTTIME, &ts);
    return ts.tv_sec;
}

void RequestReboot() {
    LOG(INFO) << "Alarm is due, rebooting";
    if (!android::base::SetProperty("sys.powerctl", "reboot,rtc")) {
        LOG(ERROR) << "Failed to request reboot";
    }
    // init reaps this process after it accepts the property.
    sleep(30);
}

std::string HandleLine(std::string_view line) {
    const auto space = line.find(' ');
    if (space == std::string_view::npos) return "ERR bad-command";
    const std::string_view cmd = line.substr(0, space);
    int64_t time_ms = 0;
    if (!android::base::ParseInt(std::string(line.substr(space + 1)), &time_ms)) {
        return "ERR bad-time";
    }

    auto rtc = RtcDevice::Open();
    if (!rtc) return "ERR no-rtc";
    const auto rtc_now = rtc->ReadSeconds();
    if (!rtc_now) return "ERR rtc";

    if (cmd == "SET") {
        const auto target = RtcAlarmSeconds(time_ms, WallNowMs(), *rtc_now, AdvanceMs());
        if (!target) return "ERR too-soon";
        if (!rtc->SetAlarmSeconds(*target)) return "ERR rtc";
        if (!StoreAlarmMs(time_ms)) {
            LOG(WARNING) << "RTC alarm is set; failed to record " << time_ms;
        }
        LOG(INFO) << "Set RTC alarm at " << *target << " for wall " << time_ms;
        return "OK";
    }
    if (cmd == "CANCEL") {
        const auto stored = LoadStoredAlarmMs();
        if (stored && *stored != time_ms) {
            LOG(INFO) << "Ignoring cancel of " << time_ms << ", stored " << *stored;
            return "OK";
        }
        if (!rtc->ClearAlarm()) return "ERR rtc";
        ClearStoredAlarm();
        LOG(INFO) << "Cleared RTC alarm";
        return "OK";
    }
    return "ERR bad-command";
}

bool ReadLine(int fd, std::string* out) {
    out->clear();
    char buf[128];
    while (out->size() < sizeof(buf)) {
        const ssize_t n = read(fd, buf, 1);
        if (n <= 0) return false;
        if (buf[0] == '\n') return true;
        if (buf[0] != '\r') out->push_back(buf[0]);
    }
    return false;
}

}  // namespace

int Serve() {
    const int fd = android_get_control_socket(kSocketName);
    if (fd < 0) {
        PLOG(ERROR) << "control socket";
        return 1;
    }
    if (listen(fd, 4) < 0) {
        PLOG(ERROR) << "listen";
        return 1;
    }
    LOG(INFO) << "Listening";
    while (true) {
        const int client = accept4(fd, nullptr, nullptr, SOCK_CLOEXEC);
        if (client < 0) {
            PLOG(ERROR) << "accept";
            continue;
        }
        std::string line;
        std::string reply = "ERR io";
        if (ReadLine(client, &line)) {
            reply = HandleLine(line);
        }
        reply.push_back('\n');
        if (write(client, reply.data(), reply.size()) < 0) {
            PLOG(ERROR) << "write";
        }
        close(client);
    }
}

int WaitForChargerAlarm() {
    auto rtc = RtcDevice::Open();
    if (!rtc) return 0;
    const auto alarm = rtc->ReadAlarmSeconds();
    const auto rtc_now = rtc->ReadSeconds();
    if (!alarm || !rtc_now) {
        LOG(INFO) << "No RTC alarm";
        return 0;
    }
    if (*alarm <= *rtc_now) {
        if (ChargerShouldRebootNow(*alarm, *rtc_now, UptimeS())) {
            RequestReboot();
        } else {
            LOG(INFO) << "RTC alarm " << *alarm << " is stale";
        }
        return 0;
    }

    const int64_t wait_s = *alarm - *rtc_now;
    LOG(INFO) << "Waiting " << wait_s << "s for the RTC alarm";
    const int tfd = timerfd_create(CLOCK_REALTIME_ALARM, TFD_CLOEXEC);
    if (tfd < 0) {
        PLOG(ERROR) << "timerfd_create";
        return 1;
    }
    struct itimerspec its = {};
    struct timespec now = {};
    clock_gettime(CLOCK_REALTIME, &now);
    its.it_value.tv_sec = now.tv_sec + wait_s;
    if (timerfd_settime(tfd, TFD_TIMER_ABSTIME, &its, nullptr) < 0) {
        PLOG(ERROR) << "timerfd_settime";
        close(tfd);
        return 1;
    }
    struct pollfd pfd;
    pfd.fd = tfd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    const int pr = poll(&pfd, 1, -1);
    close(tfd);
    if (pr < 0) {
        PLOG(ERROR) << "poll";
        return 1;
    }
    RequestReboot();
    return 0;
}
