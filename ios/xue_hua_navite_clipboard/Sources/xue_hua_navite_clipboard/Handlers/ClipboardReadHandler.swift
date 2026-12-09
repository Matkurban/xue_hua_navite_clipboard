import Flutter
import Foundation
import UIKit

enum ClipboardReadHandler {
    static func readItems(options: WireClipboardReadOptions) -> [WireClipboardItem] {
        let pb = PasteboardResolver.resolve(
            buffer: options.buffer,
            customName: options.customBufferName
        )
        let requestedCustom = options.requestedCustomFormats

        let rawItems = pb.items
        if rawItems.isEmpty {
            return []
        }

        var results: [WireClipboardItem] = []

        for itemDict in rawItems {
            var plainText: String?
            if let textVal = itemDict[ClipboardUtiTypes.plainText] as? String {
                plainText = textVal
            } else if let textData = itemDict[ClipboardUtiTypes.plainText] as? Data {
                plainText = String(data: textData, encoding: .utf8)
            }

            var html: String?
            if let htmlData = itemDict[ClipboardUtiTypes.html] as? Data {
                html = String(data: htmlData, encoding: .utf8)
            } else if let htmlStr = itemDict[ClipboardUtiTypes.html] as? String {
                html = htmlStr
            }

            var rtfBytes: [UInt8]?
            if let rtfData = itemDict[ClipboardUtiTypes.rtf] as? Data {
                rtfBytes = [UInt8](rtfData)
            }

            var markdown: String?
            if let mdData = itemDict[ClipboardUtiTypes.markdown] as? Data {
                markdown = String(data: mdData, encoding: .utf8)
            } else if let mdStr = itemDict[ClipboardUtiTypes.markdown] as? String {
                markdown = mdStr
            }

            var uriStr: String?
            if let urlVal = itemDict[ClipboardUtiTypes.url] as? URL {
                uriStr = urlVal.absoluteString
            } else if let urlStr = dataString(itemDict[ClipboardUtiTypes.url]) {
                uriStr = urlStr
            }

            var imageBytes: [UInt8]?
            if let pngData = itemDict[ClipboardUtiTypes.png] as? Data {
                imageBytes = [UInt8](pngData)
            } else if let uiImg = itemDict[ClipboardUtiTypes.png] as? UIImage,
                      let pngData = uiImg.pngData()
            {
                imageBytes = [UInt8](pngData)
            } else if let jpegData = itemDict[ClipboardUtiTypes.jpeg] as? Data,
                      let uiImg = UIImage(data: jpegData),
                      let pngData = uiImg.pngData()
            {
                imageBytes = [UInt8](pngData)
            }

            var files: [String] = []
            if let path = extractFilePath(itemDict[ClipboardUtiTypes.fileUrl]) {
                files.append(path)
            }
            if files.isEmpty,
               let urlVal = itemDict[ClipboardUtiTypes.url] as? URL,
               urlVal.isFileURL
            {
                files.append(urlVal.path)
            }

            var colorValue: Int64?
            if let uiColor = itemDict[ClipboardUtiTypes.uiKitColor] as? UIColor {
                var r: CGFloat = 0
                var g: CGFloat = 0
                var b: CGFloat = 0
                var a: CGFloat = 0
                if uiColor.getRed(&r, green: &g, blue: &b, alpha: &a) {
                    let ai = Int64(round(a * 255)) & 0xFF
                    let ri = Int64(round(r * 255)) & 0xFF
                    let gi = Int64(round(g * 255)) & 0xFF
                    let bi = Int64(round(b * 255)) & 0xFF
                    colorValue = (ai << 24) | (ri << 16) | (gi << 8) | bi
                }
            }

            var customEntries: [WireCustomFormatEntry] = []
            for fmt in requestedCustom {
                if let rawData = itemDict[fmt] as? Data {
                    customEntries.append(WireCustomFormatEntry(format: fmt, data: [UInt8](rawData)))
                } else if let rawStr = itemDict[fmt] as? String, let data = rawStr.data(using: .utf8) {
                    customEntries.append(WireCustomFormatEntry(format: fmt, data: [UInt8](data)))
                } else if let typed = itemDict[fmt] as? FlutterStandardTypedData {
                    customEntries.append(WireCustomFormatEntry(format: fmt, data: [UInt8](typed.data)))
                }
            }

            if !files.isEmpty {
                if let pt = plainText, pt.hasPrefix("file:") { plainText = nil }
                if let u = uriStr, u.hasPrefix("file:") { uriStr = nil }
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
                    files: files.isEmpty ? nil : files,
                    fileCopyMode: .copy,
                    colorValue: colorValue,
                    customFormats: customEntries.isEmpty ? nil : customEntries
                )
            )
        }

        if let urls = pb.urls, !urls.isEmpty {
            let existing = Set(results.compactMap { $0.files }.flatMap { $0 })
            let missing = urls.filter { $0.isFileURL && !existing.contains($0.path) }
            if !missing.isEmpty, results.allSatisfy({ $0.files == nil }) {
                if results.count == 1, results[0].files == nil {
                    results[0].files = missing.map { $0.path }
                } else if results.isEmpty {
                    results.append(
                        WireClipboardItem(
                            plainText: nil,
                            html: nil,
                            rtfBytes: nil,
                            markdown: nil,
                            uri: nil,
                            imageBytes: nil,
                            imageMimeType: "image/png",
                            files: missing.map { $0.path },
                            fileCopyMode: .copy,
                            colorValue: nil,
                            customFormats: nil
                        )
                    )
                }
            }
        }

        return results
    }

    private static func dataString(_ value: Any?) -> String? {
        if let s = value as? String { return s }
        if let d = value as? Data { return String(data: d, encoding: .utf8) }
        return nil
    }

    private static func extractFilePath(_ value: Any?) -> String? {
        if let url = value as? URL {
            return url.isFileURL ? url.path : url.absoluteString
        }
        if let s = value as? String {
            if s.hasPrefix("file:"), let url = URL(string: s) {
                return url.path
            }
            return s
        }
        if let d = value as? Data, let s = String(data: d, encoding: .utf8) {
            if s.hasPrefix("file:"), let url = URL(string: s) {
                return url.path
            }
            return s
        }
        return nil
    }
}
