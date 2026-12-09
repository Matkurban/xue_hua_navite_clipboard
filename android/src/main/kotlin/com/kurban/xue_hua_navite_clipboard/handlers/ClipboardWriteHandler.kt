package com.kurban.xue_hua_navite_clipboard.handlers

import android.content.ClipData
import android.content.ClipDescription
import android.content.ClipboardManager
import android.content.Context
import android.net.Uri
import android.os.Build
import android.os.PersistableBundle
import com.kurban.xue_hua_navite_clipboard.WireClipboardItem
import com.kurban.xue_hua_navite_clipboard.WireClipboardWriteOptions
import com.kurban.xue_hua_navite_clipboard.WireFileCopyMode
import com.kurban.xue_hua_navite_clipboard.XueHuaClipboardContentProvider
import com.kurban.xue_hua_navite_clipboard.constants.ClipboardMimeTypes
import com.kurban.xue_hua_navite_clipboard.listener.ClipboardChangeTracker
import com.kurban.xue_hua_navite_clipboard.storage.ClipboardShareFileStore

class ClipboardWriteHandler(
    private val fileStore: ClipboardShareFileStore,
    private val changeTracker: ClipboardChangeTracker,
) {
    fun writeItems(
        context: Context,
        manager: ClipboardManager,
        items: List<WireClipboardItem>,
        options: WireClipboardWriteOptions,
    ): Boolean {
        if (items.isEmpty()) return false

        val isSensitive = options.isSensitive
        val label = options.label ?: ClipboardMimeTypes.DEFAULT_LABEL

        val mimeTypes = mutableSetOf<String>()
        val clipItems = mutableListOf<ClipData.Item>()
        val writtenFileNames = mutableSetOf<String>()

        for (item in items) {
            val plainText = item.plainText
            val html = item.html
            val rtfBytes = item.rtfBytes
            val markdown = item.markdown
            val uriStr = item.uri
            val imageBytes = item.imageBytes
            val imageMimeType = item.imageMimeType ?: ClipboardMimeTypes.DEFAULT_IMAGE_MIME
            val files = item.files
            val colorValue = item.colorValue
            val customFormats = item.customFormats

            val effectiveText = plainText
                ?: markdown
                ?: uriStr
                ?: (if (colorValue != null) String.format("#%08X", colorValue and 0xFFFFFFFFL) else null)

            if (effectiveText != null) {
                mimeTypes.add(ClipDescription.MIMETYPE_TEXT_PLAIN)
            }
            if (html != null) {
                mimeTypes.add(ClipDescription.MIMETYPE_TEXT_HTML)
            }
            if (markdown != null) {
                mimeTypes.add(ClipboardMimeTypes.MIME_MARKDOWN)
            }
            if (colorValue != null) {
                mimeTypes.add(ClipboardMimeTypes.MIME_COLOR)
            }

            var primaryUri: Uri? = null
            var secondaryRtfUri: Uri? = null
            var secondaryUri: Uri? = null

            if (imageBytes != null && imageBytes.isNotEmpty()) {
                val ext = when {
                    imageMimeType.contains("jpeg") || imageMimeType.contains("jpg") -> "jpg"
                    imageMimeType.contains("gif") -> "gif"
                    imageMimeType.contains("webp") -> "webp"
                    else -> "png"
                }
                val imgFile = fileStore.writeBytesFile(
                    context = context,
                    prefix = "clip_img",
                    extension = ext,
                    bytes = imageBytes,
                    writtenFileNames = writtenFileNames,
                )
                primaryUri = XueHuaClipboardContentProvider.createUriForFile(context, imgFile, imageMimeType)
                mimeTypes.add(imageMimeType)
            }

            if (rtfBytes != null && rtfBytes.isNotEmpty()) {
                val rtfFile = fileStore.writeBytesFile(
                    context = context,
                    prefix = "clip_rtf",
                    extension = "rtf",
                    bytes = rtfBytes,
                    writtenFileNames = writtenFileNames,
                )
                val rtfUri = XueHuaClipboardContentProvider.createUriForFile(
                    context,
                    rtfFile,
                    ClipboardMimeTypes.MIME_RTF,
                )
                mimeTypes.add(ClipboardMimeTypes.MIME_RTF)
                if (primaryUri == null) {
                    primaryUri = rtfUri
                } else {
                    secondaryRtfUri = rtfUri
                }
            }

            if (!uriStr.isNullOrBlank()) {
                val parsedUri = Uri.parse(uriStr)
                mimeTypes.add(ClipDescription.MIMETYPE_TEXT_URILIST)
                if (primaryUri == null) {
                    primaryUri = parsedUri
                } else {
                    secondaryUri = parsedUri
                }
            }

            if (effectiveText != null || html != null || primaryUri != null) {
                clipItems.add(ClipData.Item(effectiveText, html, null, primaryUri))
            }
            if (secondaryRtfUri != null) {
                clipItems.add(ClipData.Item(null, null, null, secondaryRtfUri))
            }
            if (secondaryUri != null) {
                clipItems.add(ClipData.Item(null, null, null, secondaryUri))
            }

            if (!files.isNullOrEmpty()) {
                mimeTypes.add(ClipDescription.MIMETYPE_TEXT_URILIST)
                mimeTypes.add(ClipboardMimeTypes.MIME_FILE_COPY_MODE)
                mimeTypes.add(ClipboardMimeTypes.MIME_SHARED_FILE)
                for (filePath in files) {
                    val fileUri: Uri = when {
                        filePath.startsWith("content://") -> Uri.parse(filePath)
                        else -> {
                            val dest = fileStore.copySharedFile(
                                context = context,
                                filePath = filePath,
                                writtenFileNames = writtenFileNames,
                            )
                            XueHuaClipboardContentProvider.createUriForFile(
                                context,
                                dest,
                                ClipboardMimeTypes.MIME_SHARED_FILE,
                            )
                        }
                    }
                    clipItems.add(ClipData.Item(filePath, null, null, fileUri))
                }
            }

            if (!customFormats.isNullOrEmpty()) {
                for (entry in customFormats) {
                    val mime = entry.format
                    val data = entry.data
                    mimeTypes.add(mime)
                    val customFile = fileStore.writeBytesFile(
                        context = context,
                        prefix = "clip_custom",
                        extension = "bin",
                        bytes = data,
                        writtenFileNames = writtenFileNames,
                    )
                    val cUri = XueHuaClipboardContentProvider.createUriForFile(context, customFile, mime)
                    clipItems.add(ClipData.Item(null, null, null, cUri))
                }
            }
        }

        if (clipItems.isEmpty()) return false

        val description = ClipDescription(label, mimeTypes.toTypedArray())
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.N) {
            val extras = PersistableBundle()
            if (isSensitive) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                    extras.putBoolean(ClipDescription.EXTRA_IS_SENSITIVE, true)
                } else {
                    extras.putBoolean(ClipboardMimeTypes.EXTRA_IS_SENSITIVE_COMPAT, true)
                }
            }
            val firstItem = items.firstOrNull()
            val markdown = firstItem?.markdown
            if (markdown != null) {
                extras.putString(ClipboardMimeTypes.MIME_MARKDOWN, markdown)
            }
            val colorValue = firstItem?.colorValue
            if (colorValue != null) {
                extras.putLong(ClipboardMimeTypes.MIME_COLOR, colorValue)
            }
            if (firstItem != null) {
                extras.putString(
                    ClipboardMimeTypes.MIME_FILE_COPY_MODE,
                    if (firstItem.fileCopyMode == WireFileCopyMode.CUT) "cut" else "copy",
                )
            }
            description.extras = extras
        }

        val clipData = ClipData(description, clipItems.first())
        for (i in 1 until clipItems.size) {
            clipData.addItem(clipItems[i])
        }
        manager.setPrimaryClip(clipData)
        changeTracker.recordInternalChange(manager)
        fileStore.pruneOldFiles(context, writtenFileNames)
        return true
    }
}
