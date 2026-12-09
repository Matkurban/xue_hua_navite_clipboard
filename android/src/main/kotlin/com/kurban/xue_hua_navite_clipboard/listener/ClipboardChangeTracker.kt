package com.kurban.xue_hua_navite_clipboard.listener

import android.content.ClipboardManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import com.kurban.xue_hua_navite_clipboard.ClipboardFlutterApiRegistrar
import com.kurban.xue_hua_navite_clipboard.WireClipboardBuffer
import com.kurban.xue_hua_navite_clipboard.WireClipboardChangeEvent
import io.flutter.embedding.engine.plugins.FlutterPlugin
import java.util.concurrent.atomic.AtomicInteger

class ClipboardChangeTracker {
    private val mainHandler: Handler by lazy { Handler(Looper.getMainLooper()) }
    private val changeCounter = AtomicInteger(0)
    private val lock = Any()

    private var lastObservedTimestamp: Long = -1L
    private var lastCallbackTimeMs: Long = 0L
    private var clipChangedListener: ClipboardManager.OnPrimaryClipChangedListener? = null

    fun recordInternalChange(manager: ClipboardManager?) {
        synchronized(lock) {
            changeCounter.incrementAndGet()
            lastCallbackTimeMs = System.currentTimeMillis()
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                val ts = manager?.primaryClipDescription?.timestamp ?: 0L
                if (ts > 0L) {
                    lastObservedTimestamp = ts
                }
            }
        }
    }

    fun readCurrentChangeCount(manager: ClipboardManager?): Int {
        synchronized(lock) {
            if (manager != null && Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                val ts = manager.primaryClipDescription?.timestamp ?: 0L
                if (ts > 0L && ts != lastObservedTimestamp) {
                    lastObservedTimestamp = ts
                    return changeCounter.incrementAndGet()
                }
            }
            return changeCounter.get()
        }
    }

    fun currentCount(): Int = changeCounter.get()

    fun startListening(
        manager: ClipboardManager?,
        bindingProvider: () -> FlutterPlugin.FlutterPluginBinding?,
    ) {
        if (clipChangedListener != null || manager == null) return

        synchronized(lock) {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                val ts = manager.primaryClipDescription?.timestamp ?: 0L
                if (ts > 0L) {
                    lastObservedTimestamp = ts
                }
            }
        }

        val listener = ClipboardManager.OnPrimaryClipChangedListener {
            val now = System.currentTimeMillis()
            var shouldEmit = false
            var eventTimestamp = now
            var count = 0L

            synchronized(lock) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                    val clipTimestamp = manager.primaryClipDescription?.timestamp ?: 0L
                    if (clipTimestamp > 0L && clipTimestamp != lastObservedTimestamp) {
                        lastObservedTimestamp = clipTimestamp
                        lastCallbackTimeMs = now
                        count = changeCounter.incrementAndGet().toLong()
                        eventTimestamp = clipTimestamp
                        shouldEmit = true
                    }
                } else {
                    if (now - lastCallbackTimeMs > 50L) {
                        lastCallbackTimeMs = now
                        count = changeCounter.incrementAndGet().toLong()
                        eventTimestamp = now
                        shouldEmit = true
                    }
                }
            }

            if (shouldEmit) {
                mainHandler.post {
                    val binding = bindingProvider() ?: return@post
                    try {
                        ClipboardFlutterApiRegistrar().getInstance(binding)?.onClipboardChanged(
                            WireClipboardChangeEvent(
                                buffer = WireClipboardBuffer.GENERAL,
                                changeCount = count,
                                timestampMs = eventTimestamp,
                            )
                        )
                    } catch (_: Exception) {
                        // Ignore stale FlutterApi dispatch when engine/isolate is detaching.
                    }
                }
            }
        }

        clipChangedListener = listener
        manager.addPrimaryClipChangedListener(listener)
    }

    fun stopListening(manager: ClipboardManager?) {
        val listener = clipChangedListener ?: return
        manager?.removePrimaryClipChangedListener(listener)
        clipChangedListener = null
    }
}
