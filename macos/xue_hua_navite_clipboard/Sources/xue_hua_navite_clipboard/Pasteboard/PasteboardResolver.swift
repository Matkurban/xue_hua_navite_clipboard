import Cocoa

enum PasteboardResolver {
    static func resolve(buffer: WireClipboardBuffer, customName: String?) -> NSPasteboard {
        switch buffer {
        case .macOsFind:
            return NSPasteboard(name: .find)
        case .macOsDrag:
            return NSPasteboard(name: .drag)
        case .macOsFont:
            return NSPasteboard(name: .font)
        case .macOsRuler:
            return NSPasteboard(name: .ruler)
        case .named:
            if let name = customName, !name.isEmpty {
                return NSPasteboard(name: NSPasteboard.Name(name))
            }
            return .general
        case .general, .primarySelection:
            return .general
        }
    }
}
