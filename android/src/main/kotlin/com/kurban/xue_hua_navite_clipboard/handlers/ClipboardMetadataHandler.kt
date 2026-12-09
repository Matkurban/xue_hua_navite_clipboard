package com.kurban.xue_hua_navite_clipboard.handlers

import android.content.ClipDescription
import android.content.ClipboardManager
import android.os.Build
import android.view.textclassifier.TextClassifier
import com.kurban.xue_hua_navite_clipboard.WireClipboardDetectedPattern
import com.kurban.xue_hua_navite_clipboard.WireClipboardMetadata
import com.kurban.xue_hua_navite_clipboard.constants.ClipboardMimeTypes
import com.kurban.xue_hua_navite_clipboard.listener.ClipboardChangeTracker

class ClipboardMetadataHandler(
    private val changeTracker: ClipboardChangeTracker,
) {
    fun getMetadata(
        manager: ClipboardManager?,
        detectPatterns: Boolean,
    ): WireClipboardMetadata {
        val desc = manager?.primaryClipDescription
        if (desc == null) {
            return WireClipboardMetadata(
                changeCount = changeTracker.currentCount().toLong(),
                timestampMs = null,
                itemCount = 0L,
                hasPlainText = false,
                hasHtml = false,
                hasRtf = false,
                hasMarkdown = false,
                hasUri = false,
                hasImage = false,
                hasFiles = false,
                hasColor = false,
                rawPlatformFormats = emptyList(),
                detectedPatterns = emptyList(),
            )
        }

        val mimeList = mutableListOf<String>()
        for (i in 0 until desc.mimeTypeCount) {
            mimeList.add(desc.getMimeType(i))
        }

        val extras = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.N) desc.extras else null
        val hasPlainText = desc.hasMimeType(ClipDescription.MIMETYPE_TEXT_PLAIN)
        val hasHtml = desc.hasMimeType(ClipDescription.MIMETYPE_TEXT_HTML)
        val hasRtf = desc.hasMimeType(ClipboardMimeTypes.MIME_RTF) ||
            desc.hasMimeType(ClipboardMimeTypes.MIME_APPLICATION_RTF)
        val hasMarkdown = desc.hasMimeType(ClipboardMimeTypes.MIME_MARKDOWN) ||
            (extras?.containsKey(ClipboardMimeTypes.MIME_MARKDOWN) == true)
        val hasUri = desc.hasMimeType(ClipDescription.MIMETYPE_TEXT_URILIST)
        val hasImage = desc.hasMimeType("image/*")
        val hasFiles = extras?.containsKey(ClipboardMimeTypes.MIME_FILE_COPY_MODE) == true ||
            desc.hasMimeType(ClipboardMimeTypes.MIME_SHARED_FILE)
        val hasColor = desc.hasMimeType(ClipboardMimeTypes.MIME_COLOR) ||
            (extras?.containsKey(ClipboardMimeTypes.MIME_COLOR) == true)

        val timestampMs = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            desc.timestamp.takeIf { it > 0 }
        } else {
            null
        }

        val detectedPatterns = mutableListOf<WireClipboardDetectedPattern>()
        if (detectPatterns && Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            if (desc.classificationStatus == ClipDescription.CLASSIFICATION_COMPLETE) {
                if (desc.getConfidenceScore(TextClassifier.TYPE_URL) > 0.5f) {
                    detectedPatterns.add(WireClipboardDetectedPattern.PROBABLE_WEB_URL)
                }
                if (desc.getConfidenceScore(TextClassifier.TYPE_EMAIL) > 0.5f) {
                    detectedPatterns.add(WireClipboardDetectedPattern.EMAIL_ADDRESS)
                }
                if (desc.getConfidenceScore(TextClassifier.TYPE_PHONE) > 0.5f) {
                    detectedPatterns.add(WireClipboardDetectedPattern.PHONE_NUMBER)
                }
                if (desc.getConfidenceScore(TextClassifier.TYPE_ADDRESS) > 0.5f) {
                    detectedPatterns.add(WireClipboardDetectedPattern.POSTAL_ADDRESS)
                }
                if (desc.getConfidenceScore(TextClassifier.TYPE_FLIGHT_NUMBER) > 0.5f) {
                    detectedPatterns.add(WireClipboardDetectedPattern.FLIGHT_NUMBER)
                }
            }
        }

        return WireClipboardMetadata(
            changeCount = changeTracker.readCurrentChangeCount(manager).toLong(),
            timestampMs = timestampMs,
            itemCount = 1L,
            hasPlainText = hasPlainText,
            hasHtml = hasHtml,
            hasRtf = hasRtf,
            hasMarkdown = hasMarkdown,
            hasUri = hasUri,
            hasImage = hasImage,
            hasFiles = hasFiles,
            hasColor = hasColor,
            rawPlatformFormats = mimeList,
            detectedPatterns = detectedPatterns,
        )
    }
}
