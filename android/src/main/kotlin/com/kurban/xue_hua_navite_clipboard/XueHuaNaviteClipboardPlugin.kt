package com.kurban.xue_hua_navite_clipboard

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.os.Build
import com.kurban.xue_hua_navite_clipboard.handlers.ClipboardMetadataHandler
import com.kurban.xue_hua_navite_clipboard.handlers.ClipboardReadHandler
import com.kurban.xue_hua_navite_clipboard.handlers.ClipboardWriteHandler
import com.kurban.xue_hua_navite_clipboard.listener.ClipboardChangeTracker
import com.kurban.xue_hua_navite_clipboard.storage.ClipboardShareFileStore
import io.flutter.embedding.engine.plugins.FlutterPlugin

/** XueHuaNaviteClipboardPlugin */
class XueHuaNaviteClipboardPlugin :
    FlutterPlugin,
    ClipboardHostApi {

    private var pluginBinding: FlutterPlugin.FlutterPluginBinding? = null
    private var applicationContext: Context? = null
    private var clipboardManager: ClipboardManager? = null

    private val fileStore = ClipboardShareFileStore()
    private val changeTracker = ClipboardChangeTracker()
    private val writeHandler = ClipboardWriteHandler(fileStore, changeTracker)
    private val readHandler = ClipboardReadHandler()
    private val metadataHandler = ClipboardMetadataHandler(changeTracker)

    override fun onAttachedToEngine(flutterPluginBinding: FlutterPlugin.FlutterPluginBinding) {
        pluginBinding = flutterPluginBinding
        applicationContext = flutterPluginBinding.applicationContext
        clipboardManager =
            applicationContext?.getSystemService(Context.CLIPBOARD_SERVICE) as? ClipboardManager
        ClipboardHostApiRegistrar().register(this, flutterPluginBinding)
    }

    override fun onDetachedFromEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        stopClipboardListening()
        ClipboardHostApiRegistrar().unregister(this, binding)
        pluginBinding = null
        applicationContext = null
        clipboardManager = null
    }

    override fun writeItems(
        items: List<WireClipboardItem>,
        options: WireClipboardWriteOptions,
    ): Boolean = runClipboardOp {
        val ctx = applicationContext ?: return@runClipboardOp false
        val manager = clipboardManager ?: return@runClipboardOp false
        writeHandler.writeItems(ctx, manager, items, options)
    }

    override fun readItems(
        options: WireClipboardReadOptions,
    ): List<WireClipboardItem> = runClipboardOp {
        val ctx = applicationContext ?: return@runClipboardOp emptyList()
        val manager = clipboardManager ?: return@runClipboardOp emptyList()
        readHandler.readItems(ctx, manager, options)
    }

    override suspend fun getMetadata(
        target: WireClipboardBufferTarget,
        detectPatterns: Boolean,
    ): WireClipboardMetadata = runClipboardOp {
        metadataHandler.getMetadata(clipboardManager, detectPatterns)
    }

    override fun getChangeCount(target: WireClipboardBufferTarget): Long = runClipboardOp {
        changeTracker.readCurrentChangeCount(clipboardManager).toLong()
    }

    override fun clear(target: WireClipboardBufferTarget): Boolean = runClipboardOp {
        val manager = clipboardManager ?: return@runClipboardOp false
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            manager.clearPrimaryClip()
        } else {
            manager.setPrimaryClip(ClipData.newPlainText("", ""))
        }
        changeTracker.recordInternalChange(manager)
        applicationContext?.let { fileStore.clearAll(it) }
        true
    }

    override fun setPollingInterval(intervalMs: Long) {
        // Android uses system OnPrimaryClipChangedListener callbacks instead of polling.
    }

    override fun startClipboardListening() {
        changeTracker.startListening(clipboardManager) { pluginBinding }
    }

    override fun stopClipboardListening() {
        changeTracker.stopListening(clipboardManager)
    }

    private inline fun <T> runClipboardOp(block: () -> T): T {
        try {
            return block()
        } catch (e: FlutterError) {
            throw e
        } catch (e: SecurityException) {
            throw FlutterError(
                "BACKGROUND_RESTRICTED",
                "Clipboard access denied by Android system (apps in background cannot read clipboard on Android 10+): ${e.message}",
                null,
            )
        } catch (e: Exception) {
            throw FlutterError(
                "CLIPBOARD_ERROR",
                e.message ?: "Unknown error on Android clipboard",
                null,
            )
        }
    }
}
