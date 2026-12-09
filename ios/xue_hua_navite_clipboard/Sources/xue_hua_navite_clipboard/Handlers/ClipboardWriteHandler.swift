import Foundation
import UIKit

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
        let expirationMs = options.expirationMs

        var pbItems: [[String: Any]] = []

        for item in items {
            var dict: [String: Any] = [:]

            if let plainText = item.plainText {
                dict[ClipboardUtiTypes.plainText] = plainText
            }
            if let html = item.html, let data = html.data(using: .utf8) {
                dict[ClipboardUtiTypes.html] = data
            }
            if let rtfBytes = item.rtfBytes {
                dict[ClipboardUtiTypes.rtf] = Data(rtfBytes)
            }
            if let markdown = item.markdown, let data = markdown.data(using: .utf8) {
                dict[ClipboardUtiTypes.markdown] = data
                if dict[ClipboardUtiTypes.plainText] == nil {
                    dict[ClipboardUtiTypes.plainText] = markdown
                }
            }
            if let uriStr = item.uri, let url = URL(string: uriStr) {
                dict[ClipboardUtiTypes.url] = url
            }
            if let imageBytes = item.imageBytes {
                let rawData = Data(imageBytes)
                if let image = UIImage(data: rawData), let pngData = image.pngData() {
                    dict[ClipboardUtiTypes.png] = pngData
                } else {
                    dict[ClipboardUtiTypes.png] = rawData
                }
            }

            var extraFileUrls: [URL] = []
            if let files = item.files, !files.isEmpty {
                for (idx, filePath) in files.enumerated() {
                    let fileUrl = URL(fileURLWithPath: filePath)
                    if idx == 0 {
                        dict[ClipboardUtiTypes.fileUrl] = fileUrl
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
                dict[ClipboardUtiTypes.uiKitColor] = UIColor(red: r, green: g, blue: b, alpha: a)
            }
            if let customFormats = item.customFormats {
                for entry in customFormats {
                    dict[entry.format] = Data(entry.data)
                }
            }

            if !dict.isEmpty {
                applyPrivacyMarkers(to: &dict, isSensitive: isSensitive, isTransient: isTransient)
                pbItems.append(dict)
            }

            for extraFileUrl in extraFileUrls {
                var extraDict: [String: Any] = [ClipboardUtiTypes.fileUrl: extraFileUrl]
                applyPrivacyMarkers(to: &extraDict, isSensitive: isSensitive, isTransient: isTransient)
                pbItems.append(extraDict)
            }
        }

        guard !pbItems.isEmpty else {
            return false
        }

        var pbOptions: [UIPasteboard.OptionsKey: Any] = [:]
        if localOnly || isSensitive {
            pbOptions[.localOnly] = true
        }
        if let expMs = expirationMs, expMs > 0 {
            pbOptions[.expirationDate] = Date().addingTimeInterval(Double(expMs) / 1000.0)
        }

        pb.setItems(pbItems, options: pbOptions)
        return true
    }

    private static func applyPrivacyMarkers(
        to dict: inout [String: Any],
        isSensitive: Bool,
        isTransient: Bool
    ) {
        if isSensitive {
            dict[ClipboardUtiTypes.concealed] = Data()
        }
        if isTransient {
            dict[ClipboardUtiTypes.transient] = Data()
        }
    }
}
