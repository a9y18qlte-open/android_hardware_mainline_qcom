# Power-off alarm

Turns the device on for a clock alarm. LineageOS DeskClock already sends
the alarm time to the package `com.qualcomm.qti.poweroffalarm`. This
component is that package, plus the daemon that programs the RTC.

The RTC is armed about 90 seconds early (`vendor.alarm.advance_ms`,
default `90000`) so Android is up when the alarm is due. DeskClock's own
alarm then rings. The daemon does not draw an alarm screen.

## Pieces

| Piece | Role |
|---|---|
| `PowerOffAlarmQcom` | Receives `SET_ALARM` and `CANCEL_ALARM` |
| `poweroffalarm serve` | Programs `/dev/rtcN` while Android is running |
| `poweroffalarm wait` | In charger mode, reboots into Android when that RTC alarm comes due |

The client and the daemon talk on the `poweroffalarm` socket under
`/dev/socket`. One line in, one line out: `SET <millis>` or
`CANCEL <millis>`. `<millis>` is wall-clock time, the same value
DeskClock puts in the `time` extra.

Cancel clears the RTC only when it names the alarm that was stored, or
when nothing was stored. A cancel for a different time is ignored.

The wall-clock time of the programmed alarm is kept in
`/data/vendor/qcom_poweroffalarm/alarm_ms`. The RTC register is the
alarm. The file only exists so a later cancel can be matched after the
daemon restarts.

## RTC

The daemon uses the first RTC under `/sys/class/rtc` that has a
`wakealarm` attribute, preferring one whose `hctosys` is `1`. If none
advertise `wakealarm`, it uses `/dev/rtc0`.

The RTC clock and the wall clock are not the same on every device. The
daemon reads the RTC, then adds the wall-clock delta (minus the advance)
to that reading.

`RTC_WKALM_SET` is the kernel interface. Wake from suspend is that ioctl.
Power-on from a full shutdown only happens when the RTC driver also arms
the PMIC power-on alarm.

The mainline `rtc-pm8xxx` driver (`kernel/mainline/sm7150-mainline`) does
that by setting `alarm_en` when the alarm is enabled. There is no
`poweron_alarm` module parameter. It also keeps a time offset: `read_time`
adds it and `set_alarm` subtracts it before writing the raw counter.
Userspace must use the ioctl clock, not the raw register. This daemon does.

## Charger mode

`vendor.poweroffalarm-charger` is `class charger`, so it runs only while
the device is off and plugged in. logd is not running then, so `wait`
logs through the kernel log (`/dev/kmsg`). It reboots with `sys.powerctl=reboot,rtc`
when the RTC alarm is due and not stale (more than about a minute past,
plus time already spent booting). It does nothing when no alarm is set.

## Properties

| Property | Default | Meaning |
|---|---|---|
| `vendor.alarm.advance_ms` | `90000` | How early to arm the RTC, in milliseconds. `0` arms it at the alarm time. |

## Build

The APEX is `org.mainline.qcom.poweroffalarm`. `device/mainline/qcom-common` installs
it when `TARGET_USES_POWEROFF_ALARM` is true (the default). Set it to
`false` to leave the component out.

`m poweroffalarm_test` builds the host test for the scheduling rules.
