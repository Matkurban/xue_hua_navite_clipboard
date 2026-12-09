import Cocoa

enum ClipboardMetadataHandler {
    static func getMetadata(
        target: WireClipboardBufferTarget,
        detectPatterns: Bool
    ) -> WireClipboardMetadata {
        let pb = PasteboardResolver.resolve(
            buffer: target.buffer,
            customName: target.customBufferName
        )
        let rawTypes = (pb.types ?? []).map { $0.rawValue }
        let typeSet = Set(pb.types ?? [])

        let hasPlainText = typeSet.contains(.string)
        let hasHtml = typeSet.contains(.html)
        let hasRtf = typeSet.contains(.rtf)
        let hasMarkdown = typeSet.contains(ClipboardPasteboardTypes.markdown)
        let hasUri = typeSet.contains(.URL)
        let hasImage = typeSet.contains(.png) || typeSet.contains(.tiff)
        let hasFiles = typeSet.contains(.fileURL) || rawTypes.contains("NSFilenamesPboardType")
        let hasColor = typeSet.contains(.color)

        var detectedPatterns: [WireClipboardDetectedPattern] = []
        if detectPatterns,
           let str = pb.string(forType: .string)?.trimmingCharacters(in: .whitespacesAndNewlines)
        {
            if str.hasPrefix("http://") || str.hasPrefix("https://") {
                detectedPatterns.append(.probableWebUrl)
            }
            if Double(str) != nil {
                detectedPatterns.append(.number)
            }
        }

        return WireClipboardMetadata(
            changeCount: Int64(pb.changeCount),
            timestampMs: nil,
            itemCount: Int64(pb.pasteboardItems?.count ?? 0),
            hasPlainText: hasPlainText,
            hasHtml: hasHtml,
            hasRtf: hasRtf,
            hasMarkdown: hasMarkdown,
            hasUri: hasUri,
            hasImage: hasImage,
            hasFiles: hasFiles,
            hasColor: hasColor,
            rawPlatformFormats: rawTypes,
            detectedPatterns: detectedPatterns
        )
    }
}
