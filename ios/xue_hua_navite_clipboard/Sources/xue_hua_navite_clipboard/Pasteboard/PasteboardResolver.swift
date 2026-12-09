import UIKit

enum PasteboardResolver {
    static func resolve(buffer: WireClipboardBuffer, customName: String?) -> UIPasteboard {
        if buffer == .named, let name = customName, !name.isEmpty {
            return UIPasteboard(name: UIPasteboard.Name(name), create: true) ?? .general
        }
        return .general
    }
}
