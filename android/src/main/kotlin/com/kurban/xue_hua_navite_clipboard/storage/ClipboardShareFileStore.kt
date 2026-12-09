package com.kurban.xue_hua_navite_clipboard.storage

import android.content.Context
import com.kurban.xue_hua_navite_clipboard.XueHuaClipboardContentProvider
import java.io.File
import java.io.FileOutputStream
import java.util.concurrent.atomic.AtomicLong
import androidx.core.net.toUri

class ClipboardShareFileStore {
    private val sequence = AtomicLong(0L)

    fun writeBytesFile(
        context: Context,
        prefix: String,
        extension: String,
        bytes: ByteArray,
        writtenFileNames: MutableSet<String>,
    ): File {
        val shareDir = XueHuaClipboardContentProvider.getShareDir(context)
        val seq = sequence.incrementAndGet()
        val fileName = "${prefix}_${System.currentTimeMillis()}_${seq}.$extension"
        val file = File(shareDir, fileName)
        FileOutputStream(file).use { it.write(bytes) }
        writtenFileNames.add(file.name)
        return file
    }

    fun copySharedFile(
        context: Context,
        filePath: String,
        writtenFileNames: MutableSet<String>,
    ): File {
        val shareDir = XueHuaClipboardContentProvider.getShareDir(context)
        val src = if (filePath.startsWith("file://")) {
            File(filePath.toUri().path ?: filePath)
        } else {
            File(filePath)
        }
        val safeName = src.name.replace(Regex("[^a-zA-Z0-9._-]"), "_")
        val seq = sequence.incrementAndGet()
        val dest = File(shareDir, "clip_file_${System.currentTimeMillis()}_${seq}_$safeName")
        if (src.exists() && src.isFile) {
            src.copyTo(dest, overwrite = true)
        } else {
            dest.writeBytes(ByteArray(0))
        }
        writtenFileNames.add(dest.name)
        return dest
    }

    fun pruneOldFiles(context: Context, keepFileNames: Set<String>) {
        val shareDir = XueHuaClipboardContentProvider.getShareDir(context)
        val children = shareDir.listFiles() ?: return
        for (child in children) {
            if (child.isFile && !keepFileNames.contains(child.name)) {
                child.delete()
            }
        }
    }

    fun clearAll(context: Context) {
        pruneOldFiles(context, emptySet())
    }
}
