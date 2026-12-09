import Cocoa

enum ClipboardReadHandler {
    static func readItems(options: WireClipboardReadOptions) -> [WireClipboardItem] {
        let pb = PasteboardResolver.resolve(
            buffer: options.buffer,
            customName: options.customBufferName
        )
        let requestedCustom = options.requestedCustomFormats

        guard let pbItems = pb.pasteboardItems, !pbItems.isEmpty else {
            return []
        }

        var allFilePaths: [String] = []
        if let fileUrls = pb.readObjects(
            forClasses: [NSURL.self],
            options: [.urlReadingFileURLsOnly: true]
        ) as? [URL] {
            allFilePaths = fileUrls.map { $0.path }
        }

        var results: [WireClipboardItem] = []

        for (index, item) in pbItems.enumerated() {
            let plainText = item.string(forType: .string)
            let html = item.string(forType: .html)

            var rtfBytes: [UInt8]?
            if let rtfData = item.data(forType: .rtf) {
                rtfBytes = [UInt8](rtfData)
            }

            let markdown = item.string(forType: ClipboardPasteboardTypes.markdown)

            var uriStr = item.string(forType: .URL)
            if uriStr == nil,
               let text = plainText?.trimmingCharacters(in: .whitespacesAndNewlines),
               text.hasPrefix("http://") || text.hasPrefix("https://")
            {
                uriStr = text
            }

            var imageBytes: [UInt8]?
            if let pngData = item.data(forType: .png) {
                imageBytes = [UInt8](pngData)
            } else if let tiffData = item.data(forType: .tiff),
                      let bitmapRep = NSBitmapImageRep(data: tiffData),
                      let pngData = bitmapRep.representation(using: .png, properties: [:])
            {
                imageBytes = [UInt8](pngData)
            }

            var colorValue: Int64?
            if let colorData = item.data(forType: .color),
               let nsColor = try? NSKeyedUnarchiver.unarchivedObject(
                   ofClass: NSColor.self,
                   from: colorData
               ),
               let srgb = nsColor.usingColorSpace(.sRGB)
            {
                let ai = Int64(round(srgb.alphaComponent * 255)) & 0xFF
                let ri = Int64(round(srgb.redComponent * 255)) & 0xFF
                let gi = Int64(round(srgb.greenComponent * 255)) & 0xFF
                let bi = Int64(round(srgb.blueComponent * 255)) & 0xFF
                colorValue = (ai << 24) | (ri << 16) | (gi << 8) | bi
            }

            var customEntries: [WireCustomFormatEntry] = []
            for fmt in requestedCustom {
                let pbType = NSPasteboard.PasteboardType(fmt)
                if let rawData = item.data(forType: pbType) {
                    customEntries.append(WireCustomFormatEntry(format: fmt, data: [UInt8](rawData)))
                } else if index == 0, let rawData = pb.data(forType: pbType) {
                    customEntries.append(WireCustomFormatEntry(format: fmt, data: [UInt8](rawData)))
                }
            }

            results.append(
                WireClipboardItem(
                    plainText: plainText,
                    html: html,
                    rtfBytes: rtfBytes,
                    markdown: markdown,
                    uri: uriStr,
                    imageBytes: imageBytes,
                    imageMimeType: "image/png",
                    files: (index == 0 && !allFilePaths.isEmpty) ? allFilePaths : nil,
                    fileCopyMode: .copy,
                    colorValue: colorValue,
                    customFormats: customEntries.isEmpty ? nil : customEntries
                )
            )
        }

        return results
    }
}
