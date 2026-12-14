/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
package com.qualcomm.qti.poweroffalarm

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.net.LocalSocket
import android.net.LocalSocketAddress
import android.util.Log
import java.io.BufferedReader
import java.io.InputStreamReader
import java.io.PrintWriter
import kotlin.concurrent.thread

/** DeskClock sends these actions to this package. The daemon owns the RTC. */
class PowerOffAlarmReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        val action = intent.action ?: return
        val time = intent.getLongExtra(EXTRA_TIME, 0L)
        val command =
            when (action) {
                ACTION_SET -> "SET $time"
                ACTION_CANCEL -> "CANCEL $time"
                else -> return
            }
        val pending = goAsync()
        thread(name = "poweroffalarm") {
            try {
                val reply = transact(command)
                Log.i(TAG, "$command -> $reply")
            } catch (e: Exception) {
                Log.e(TAG, "Failed to reach the alarm daemon", e)
            } finally {
                pending.finish()
            }
        }
    }

    private fun transact(command: String): String {
        LocalSocket().use { socket ->
            socket.connect(LocalSocketAddress(SOCKET_NAME, LocalSocketAddress.Namespace.RESERVED))
            socket.soTimeout = 2000
            PrintWriter(socket.outputStream, true).println(command)
            return BufferedReader(InputStreamReader(socket.inputStream)).readLine() ?: ""
        }
    }

    companion object {
        private const val TAG = "QcomPowerOffAlarm"
        private const val SOCKET_NAME = "poweroffalarm"
        private const val EXTRA_TIME = "time"
        private const val ACTION_SET = "org.codeaurora.poweroffalarm.action.SET_ALARM"
        private const val ACTION_CANCEL = "org.codeaurora.poweroffalarm.action.CANCEL_ALARM"
    }
}
