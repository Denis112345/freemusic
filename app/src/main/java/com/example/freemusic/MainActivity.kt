package com.example.freemusic

import android.content.Intent
import android.net.VpnService
import android.os.ParcelFileDescriptor
import java.io.FileOutputStream
import java.io.FileInputStream
import kotlin.concurrent.thread

class MyVpnService : VpnService() {
    private var vpnInterface: ParcelFileDescriptor ?= null;

    companion object {
        init {
            System.loadLibrary("native-lib")
        }
    }

    external fun processPacket(packetData: ByteArray): ByteArray
}
