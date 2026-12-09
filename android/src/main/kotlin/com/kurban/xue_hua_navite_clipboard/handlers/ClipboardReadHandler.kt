package com.kurban.xue_hua_navite_clipboard.handlers

import android.content.ClipboardManager
import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import com.kurban.xue_hua_navite_clipboard.WireClipboardItem
import com.kurban.xue_hua_navite_clipboard.WireClipboardReadOptions
import com.kurban.xue_hua_navite_clipboard.WireCustomFormatEntry
import com.kurban.xue_hua_navite_clipboard.WireFileCopyMode
import com.kurban.xue_hua_navite_clipboard.constants.ClipboardMimeTypes
import java.io.ByteArrayOutputStream

class ClipboardReadHandler {
    fun readItems(
        context: Context,
        manager: ClipboardManager,
        options: WireClipboardReadOptions,
    ): List<WireClipboardItem> {
        val clip = manager.primaryClip ?: return emptyList()
        if (clip.itemCount == 0) return emptyList()

        val description = clip.description
        val extras =
            description?.extras
        val markdownExtra = extras?.getString(ClipboardMimeTypes.MIME_MARKDOWN)
        val colorExtra = if (extras != null && extras.containsKey(ClipboardMimeTypes.MIME_COLOR)) {
            extras.getLong(ClipboardMimeTypes.MIME_COLOR)
        } else {
            null
        }
        val fileCopyModeExtra =
            if (extras?.getString(ClipboardMimeTypes.MIME_FILE_COPY_MODE) == "cut") {
                WireFileCopyMode.CUT
            } else {
                WireFileCopyMode.COPY
            }

        val requestedCustomSet = options.requestedCustomFormats.toSet()
        val targetFormat = options.targetFormat

        val collectedFiles = mutableListOf<String>()
        val collectedCustom = mutableListOf<WireCustomFormatEntry>()
        var collectedRtf: ByteArray? = null
        val parsedItems = mutableListOf<WireClipboardItem>()

        for (i in 0 until clip.itemCount) {
            val item = clip.getItemAt(i)
            val text = item.text?.toString()
            val html = item.htmlText
            val uri = item.uri

            var rtfBytes: ByteArray? = null
            var imageBytes: ByteArray? = null
            var imageMime = ClipboardMimeTypes.DEFAULT_IMAGE_MIME
            var parsedUriStr: String? = null
            var isAuxiliaryOnly = false

            if (uri != null) {
                val scheme = uri.scheme?.lowercase()
                if (scheme == "file") {
                    uri.path?.let { collectedFiles.add(it) }
                    if (html == null && (text.isNullOrBlank() || text == uri.path || text == uri.toString())) {
                        isAuxiliaryOnly = true
                    }
                } else if (scheme == "content") {
                    val mime =
                        context.contentResolver.getType(uri) ?: uri.getQueryParameter("mime") ?: ""
                    val textLooksLikePath = !text.isNullOrBlank() && (
                            text.startsWith("/") ||
                                    text.startsWith("file://") ||
                                    text.startsWith("content://")
                            )
                    val isSharedFile = mime == ClipboardMimeTypes.MIME_SHARED_FILE || (
                            textLooksLikePath &&
                                    extras?.containsKey(ClipboardMimeTypes.MIME_FILE_COPY_MODE) == true &&
                                    !mime.startsWith("image/") &&
                                    mime != ClipboardMimeTypes.MIME_RTF &&
                                    mime != ClipboardMimeTypes.MIME_APPLICATION_RTF
                            )
                    when {
                        isSharedFile -> {
                            collectedFiles.add(text ?: uri.toString())
                            isAuxiliaryOnly = true
                        }

                        mime.startsWith("image/") -> {
                            context.contentResolver.openInputStream(uri)?.use { input ->
                                val rawBytes = input.readBytes()
                                val bmp = BitmapFactory.decodeByteArray(rawBytes, 0, rawBytes.size)
                                if (bmp != null) {
                                    val out = ByteArrayOutputStream()
                                    bmp.compress(Bitmap.CompressFormat.PNG, 100, out)
                                    imageBytes = out.toByteArray()
                                    imageMime = ClipboardMimeTypes.DEFAULT_IMAGE_MIME
                                } else {
                                    imageBytes = rawBytes
                                    imageMime = mime
                                }
                            }
                        }

                        mime == ClipboardMimeTypes.MIME_RTF || mime == ClipboardMimeTypes.MIME_APPLICATION_RTF -> {
                            val bytes =
                                context.contentResolver.openInputStream(uri)?.use { it.readBytes() }
                            if (text == null && html == null) {
                                if (bytes != null) {
                                    val lastIdx = parsedItems.lastIndex
                                    if (lastIdx >= 0 && parsedItems[lastIdx].rtfBytes == null) {
                                        parsedItems[lastIdx] =
                                            parsedItems[lastIdx].copy(rtfBytes = bytes)
                                    } else if (collectedRtf == null) {
                                        collectedRtf = bytes
                                    }
                                }
                                isAuxiliaryOnly = true
                            } else {
                                rtfBytes = bytes
                            }
                        }

                        mime.isNotEmpty() -> {
                            if (requestedCustomSet.contains(mime) || targetFormat == mime) {
                                context.contentResolver.openInputStream(uri)?.use { input ->
                                    collectedCustom.add(
                                        WireCustomFormatEntry(
                                            format = mime,
                                            data = input.readBytes()
                                        )
                                    )
                                }
                            }
                            if (text == null && html == null) {
                                isAuxiliaryOnly = true
                            }
                        }
                    }
                } else if (scheme == "http" || scheme == "https" || scheme == "mailto") {
                    val urlString = uri.toString()
                    if (text == null && html == null && parsedItems.isNotEmpty() && parsedItems.last().uri == null) {
                        val lastIdx = parsedItems.lastIndex
                        parsedItems[lastIdx] = parsedItems[lastIdx].copy(uri = urlString)
                        isAuxiliaryOnly = true
                    } else {
                        parsedUriStr = urlString
                    }
                }
            }

            if (isAuxiliaryOnly) {
                continue
            }

            if (parsedUriStr == null && !text.isNullOrBlank()) {
                val trimmed = text.trim()
                if (trimmed.startsWith("http://") || trimmed.startsWith("https://")) {
                    parsedUriStr = trimmed
                }
            }

            val isFirstPrimary = parsedItems.isEmpty()
            parsedItems.add(
                WireClipboardItem(
                    plainText = text,
                    html = html,
                    rtfBytes = rtfBytes,
                    markdown = if (isFirstPrimary) markdownExtra else null,
                    uri = parsedUriStr,
                    imageBytes = imageBytes,
                    imageMimeType = imageMime,
                    files = null,
                    fileCopyMode = fileCopyModeExtra,
                    colorValue = if (isFirstPrimary) colorExtra else null,
                    customFormats = null,
                )
            )
        }

        if (parsedItems.isEmpty()) {
            if (collectedFiles.isNotEmpty() ||
                collectedCustom.isNotEmpty() ||
                collectedRtf != null ||
                markdownExtra != null ||
                colorExtra != null
            ) {
                parsedItems.add(
                    WireClipboardItem(
                        plainText = null,
                        html = null,
                        rtfBytes = collectedRtf,
                        markdown = markdownExtra,
                        uri = null,
                        imageBytes = null,
                        imageMimeType = ClipboardMimeTypes.DEFAULT_IMAGE_MIME,
                        files = collectedFiles.ifEmpty { null },
                        fileCopyMode = fileCopyModeExtra,
                        colorValue = colorExtra,
                        customFormats = collectedCustom.ifEmpty { null },
                    )
                )
            }
        } else if (collectedFiles.isNotEmpty() || collectedCustom.isNotEmpty() || collectedRtf != null) {
            parsedItems[0] = parsedItems[0].copy(
                rtfBytes = parsedItems[0].rtfBytes ?: collectedRtf,
                files = collectedFiles.ifEmpty { null },
                customFormats = collectedCustom.ifEmpty { null },
            )
        }

        return parsedItems
    }
}
