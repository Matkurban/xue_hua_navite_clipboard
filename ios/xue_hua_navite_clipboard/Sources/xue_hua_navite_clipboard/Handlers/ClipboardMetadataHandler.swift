import Foundation
import UIKit

enum ClipboardMetadataHandler {
    static func getMetadata(
        target: WireClipboardBufferTarget,
        detectPatterns: Bool
    ) async -> WireClipboardMetadata {
        let pb = PasteboardResolver.resolve(
            buffer: target.buffer,
            customName: target.customBufferName
        )

        let allTypes = pb.types
        let lowerTypes = Set(allTypes.map { $0.lowercased() })

        let hasPlainText = pb.hasStrings || lowerTypes.contains(ClipboardUtiTypes.plainText)
        let hasHtml = lowerTypes.contains(ClipboardUtiTypes.html) || lowerTypes.contains("text/html")
        let hasRtf = lowerTypes.contains(ClipboardUtiTypes.rtf) || lowerTypes.contains("text/rtf")
        let hasMarkdown = lowerTypes.contains(ClipboardUtiTypes.markdown)
            || lowerTypes.contains("text/markdown")
        let hasUri = pb.hasURLs || lowerTypes.contains(ClipboardUtiTypes.url)
        let hasImage = pb.hasImages
            || lowerTypes.contains(ClipboardUtiTypes.png)
            || lowerTypes.contains(ClipboardUtiTypes.jpeg)
        let hasFiles = lowerTypes.contains(ClipboardUtiTypes.fileUrl)
        let hasColor = pb.hasColors

        if detectPatterns {
            let probableWebURL: PartialKeyPath<UIPasteboard.DetectedValues> = \.probableWebURL
            let probableWebSearch: PartialKeyPath<UIPasteboard.DetectedValues> = \.probableWebSearch
            let number: PartialKeyPath<UIPasteboard.DetectedValues> = \.number
            let emailAddresses: PartialKeyPath<UIPasteboard.DetectedValues> = \.emailAddresses
            let phoneNumbers: PartialKeyPath<UIPasteboard.DetectedValues> = \.phoneNumbers
            let postalAddresses: PartialKeyPath<UIPasteboard.DetectedValues> = \.postalAddresses
            let flightNumbers: PartialKeyPath<UIPasteboard.DetectedValues> = \.flightNumbers
            let shipmentTrackingNumbers: PartialKeyPath<UIPasteboard.DetectedValues> =
                \.shipmentTrackingNumbers
            let moneyAmounts: PartialKeyPath<UIPasteboard.DetectedValues> = \.moneyAmounts
            let patternsToCheck: Set<PartialKeyPath<UIPasteboard.DetectedValues>> = [
                probableWebURL,
                probableWebSearch,
                number,
                emailAddresses,
                phoneNumbers,
                postalAddresses,
                flightNumbers,
                shipmentTrackingNumbers,
                moneyAmounts,
            ]

            return await withCheckedContinuation { continuation in
                pb.detectPatterns(for: patternsToCheck) { detectResult in
                    var detected: [WireClipboardDetectedPattern] = []
                    if case let .success(found) = detectResult {
                        if found.contains(probableWebURL) { detected.append(.probableWebUrl) }
                        if found.contains(probableWebSearch) { detected.append(.probableWebSearch) }
                        if found.contains(number) { detected.append(.number) }
                        if found.contains(emailAddresses) { detected.append(.emailAddress) }
                        if found.contains(phoneNumbers) { detected.append(.phoneNumber) }
                        if found.contains(postalAddresses) { detected.append(.postalAddress) }
                        if found.contains(flightNumbers) { detected.append(.flightNumber) }
                        if found.contains(shipmentTrackingNumbers) {
                            detected.append(.shipmentTrackingNumber)
                        }
                        if found.contains(moneyAmounts) { detected.append(.moneyAmount) }
                    }
                    continuation.resume(
                        returning: WireClipboardMetadata(
                            changeCount: Int64(pb.changeCount),
                            timestampMs: nil,
                            itemCount: Int64(pb.numberOfItems),
                            hasPlainText: hasPlainText,
                            hasHtml: hasHtml,
                            hasRtf: hasRtf,
                            hasMarkdown: hasMarkdown,
                            hasUri: hasUri,
                            hasImage: hasImage,
                            hasFiles: hasFiles,
                            hasColor: hasColor,
                            rawPlatformFormats: allTypes,
                            detectedPatterns: detected
                        )
                    )
                }
            }
        }

        return WireClipboardMetadata(
            changeCount: Int64(pb.changeCount),
            timestampMs: nil,
            itemCount: Int64(pb.numberOfItems),
            hasPlainText: hasPlainText,
            hasHtml: hasHtml,
            hasRtf: hasRtf,
            hasMarkdown: hasMarkdown,
            hasUri: hasUri,
            hasImage: hasImage,
            hasFiles: hasFiles,
            hasColor: hasColor,
            rawPlatformFormats: allTypes,
            detectedPatterns: []
        )
    }
}
