import Cocoa

enum ClipboardWriteHandler {
    static func writeItems(
        items: [WireClipboardItem],
        options: WireClipboardWriteOptions
    ) -> Bool {
        guard !items.isEmpty else {
            return false
        }

        let pb = PasteboardResolver.resolve(
            buffer: options.buffer,
            customName: options.customBufferName
        )
        let isSensitive = options.isSensitive
        let isTransient = options.isTransient
        let localOnly = options.localOnly

        if localOnly || isSensitive {
            pb.prepareForNewContents(with: .currentHostOnly)
        } else {
            pb.clearContents()
        }

        var pasteboardItems: [NSPasteboardItem] = []
        // Custom MIME/UTI payloads: NSPasteboardItem + writeObjects can drop non-UTI
        // types on modern macOS, so we apply them with addTypes/setData after.
        var deferredCustom: [(NSPasteboard.PasteboardType, Data)] = []

        for item in items {
            let pbItem = NSPasteboardItem()
            var hasItemData = false
            var extraFileUrls: [URL] = []

            if let plainText = item.plainText {
                pbItem.setString(plainText, forType: .string)
                hasItemData = true
            }
            if let html = item.html {
                pbItem.setString(html, forType: .html)
                hasItemData = true
            }
            if let rtfBytes = item.rtfBytes {
                pbItem.setData(Data(rtfBytes), forType: .rtf)
                hasItemData = true
            }
            if let markdown = item.markdown {
                pbItem.setString(markdown, forType: ClipboardPasteboardTypes.markdown)
                if item.plainText == nil {
                    pbItem.setString(markdown, forType: .string)
                }
                hasItemData = true
            }
            if let uriStr = item.uri {
                pbItem.setString(uriStr, forType: .URL)
                if item.plainText == nil {
                    pbItem.setString(uriStr, forType: .string)
                }
                hasItemData = true
            }
            if let imageBytes = item.imageBytes {
                let rawData = Data(imageBytes)
                if let nsImage = NSImage(data: rawData),
                   let tiffData = nsImage.tiffRepresentation,
                   let bitmapRep = NSBitmapImageRep(data: tiffData),
                   let pngData = bitmapRep.representation(using: .png, properties: [:])
                {
                    pbItem.setData(pngData, forType: .png)
                    pbItem.setData(tiffData, forType: .tiff)
                } else {
                    pbItem.setData(rawData, forType: .png)
                }
                hasItemData = true
            }
            if let files = item.files, !files.isEmpty {
                for (idx, filePath) in files.enumerated() {
                    let fileUrl = URL(fileURLWithPath: filePath)
                    if idx == 0 {
                        pbItem.setString(fileUrl.absoluteString, forType: .fileURL)
                        hasItemData = true
                    } else {
                        extraFileUrls.append(fileUrl)
                    }
                }
            }
            if let colorValue = item.colorValue {
                let a = CGFloat((colorValue >> 24) & 0xFF) / 255.0
                let r = CGFloat((colorValue >> 16) & 0xFF) / 255.0
                let g = CGFloat((colorValue >> 8) & 0xFF) / 255.0
                let b = CGFloat(colorValue & 0xFF) / 255.0
                let nsColor = NSColor(srgbRed: r, green: g, blue: b, alpha: a)
                if let colorData = try? NSKeyedArchiver.archivedData(
                    withRootObject: nsColor,
                    requiringSecureCoding: false
                ) {
                    pbItem.setData(colorData, forType: .color)
                    hasItemData = true
                }
            }
            if let customFormats = item.customFormats {
                for entry in customFormats {
                    let pbType = NSPasteboard.PasteboardType(entry.format)
                    let data = Data(entry.data)
                    pbItem.setData(data, forType: pbType)
                    deferredCustom.append((pbType, data))
                    hasItemData = true
                }
            }

            if hasItemData {
                applyPrivacyMarkers(to: pbItem, isSensitive: isSensitive, isTransient: isTransient)
                pasteboardItems.append(pbItem)
            }

            for extraFileUrl in extraFileUrls {
                let extraItem = NSPasteboardItem()
                extraItem.setString(extraFileUrl.absoluteString, forType: .fileURL)
                applyPrivacyMarkers(to: extraItem, isSensitive: isSensitive, isTransient: isTransient)
                pasteboardItems.append(extraItem)
            }
        }

        if pasteboardItems.isEmpty {
            return false
        }

        let wrote = pb.writeObjects(pasteboardItems)

        if !deferredCustom.isEmpty {
            let customTypes = deferredCustom.map { $0.0 }
            pb.addTypes(customTypes, owner: nil)
            for (pbType, data) in deferredCustom {
                pb.setData(data, forType: pbType)
            }
        }

        return wrote
    }

    private static func applyPrivacyMarkers(
        to item: NSPasteboardItem,
        isSensitive: Bool,
        isTransient: Bool
    ) {
        if isSensitive {
            item.setData(Data(), forType: ClipboardPasteboardTypes.concealed)
        }
        if isTransient {
            item.setData(Data(), forType: ClipboardPasteboardTypes.transient)
            item.setData(Data(), forType: ClipboardPasteboardTypes.autoGenerated)
        }
    }
}
