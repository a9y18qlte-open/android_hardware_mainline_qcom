/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

// Listen for SET and CANCEL from the DeskClock client.
int Serve();

// Charger mode: reboot into Android when the RTC alarm comes due.
int WaitForChargerAlarm();
