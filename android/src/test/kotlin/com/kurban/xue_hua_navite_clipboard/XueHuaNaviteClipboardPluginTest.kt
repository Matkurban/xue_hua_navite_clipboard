package com.kurban.xue_hua_navite_clipboard

import android.content.ClipDescription
import android.content.ClipboardManager
import android.content.Context
import com.kurban.xue_hua_navite_clipboard.handlers.ClipboardMetadataHandler
import com.kurban.xue_hua_navite_clipboard.listener.ClipboardChangeTracker
import com.kurban.xue_hua_navite_clipboard.storage.ClipboardShareFileStore
import org.mockito.Mockito.mock
import org.mockito.Mockito.never
import org.mockito.Mockito.verify
import org.mockito.Mockito.`when`
import java.io.File
import java.nio.file.Files
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertTrue

internal class XueHuaNaviteClipboardPluginTest {
    @Test
    fun getChangeCount_returnsZeroWhenNotAttached() {
        val plugin = XueHuaNaviteClipboardPlugin()
        val target = WireClipboardBufferTarget(buffer = WireClipboardBuffer.GENERAL)

        assertEquals(0L, plugin.getChangeCount(target))
    }

    @Test
    fun clear_returnsFalseWhenNotAttached() {
        val plugin = XueHuaNaviteClipboardPlugin()
        val target = WireClipboardBufferTarget(buffer = WireClipboardBuffer.GENERAL)

        assertFalse(plugin.clear(target))
    }

    @Test
    fun setPollingInterval_acceptsCustomIntervalWithoutContext() {
        val plugin = XueHuaNaviteClipboardPlugin()
        plugin.setPollingInterval(250L)
    }

    @Test
    fun shareFileStore_generatesUniqueNamesAndPrunesOldFiles() {
        val tempDir = Files.createTempDirectory("clip_store_test").toFile()
        try {
            val context = mock(Context::class.java)
            `when`(context.cacheDir).thenReturn(tempDir)

            val store = ClipboardShareFileStore()
            val batch1 = mutableSetOf<String>()
            val f1 = store.writeBytesFile(context, "clip_custom", "bin", byteArrayOf(1, 2), batch1)
            val f2 = store.writeBytesFile(context, "clip_custom", "bin", byteArrayOf(3, 4), batch1)

            assertNotEquals(f1.name, f2.name)
            assertContentEquals(byteArrayOf(1, 2), f1.readBytes())
            assertContentEquals(byteArrayOf(3, 4), f2.readBytes())

            // Copy two identically named files from different directories.
            val dirA = File(tempDir, "a").apply { mkdirs() }
            val dirB = File(tempDir, "b").apply { mkdirs() }
            val srcA = File(dirA, "same.txt").apply { writeText("from-a") }
            val srcB = File(dirB, "same.txt").apply { writeText("from-b") }

            val batch2 = mutableSetOf<String>()
            val copiedA = store.copySharedFile(context, srcA.absolutePath, batch2)
            val copiedB = store.copySharedFile(context, srcB.absolutePath, batch2)

            assertNotEquals(copiedA.name, copiedB.name)
            assertEquals("from-a", copiedA.readText())
            assertEquals("from-b", copiedB.readText())

            // Prune should remove batch1 files while keeping batch2 files.
            store.pruneOldFiles(context, batch2)
            assertFalse(f1.exists())
            assertFalse(f2.exists())
            assertTrue(copiedA.exists())
            assertTrue(copiedB.exists())

            // clearAll should remove all cached files.
            store.clearAll(context)
            assertFalse(copiedA.exists())
            assertFalse(copiedB.exists())
        } finally {
            tempDir.deleteRecursively()
        }
    }

    @Test
    fun changeTracker_recordInternalChangeIncrementsMonotonically() {
        val tracker = ClipboardChangeTracker()
        assertEquals(0, tracker.currentCount())
        tracker.recordInternalChange(null)
        assertEquals(1, tracker.currentCount())
        tracker.recordInternalChange(null)
        assertEquals(2, tracker.currentCount())
    }

    @Test
    fun metadataHandler_neverReadsPrimaryClip() {
        val manager = mock(ClipboardManager::class.java)
        val desc = mock(ClipDescription::class.java)
        `when`(manager.primaryClipDescription).thenReturn(desc)
        `when`(desc.mimeTypeCount).thenReturn(0)
        `when`(desc.hasMimeType(ClipDescription.MIMETYPE_TEXT_PLAIN)).thenReturn(true)

        val tracker = ClipboardChangeTracker()
        val handler = ClipboardMetadataHandler(tracker)
        val meta = handler.getMetadata(manager, detectPatterns = false)

        assertEquals(1L, meta.itemCount)
        assertTrue(meta.hasPlainText)
        verify(manager, never()).primaryClip
    }
}
