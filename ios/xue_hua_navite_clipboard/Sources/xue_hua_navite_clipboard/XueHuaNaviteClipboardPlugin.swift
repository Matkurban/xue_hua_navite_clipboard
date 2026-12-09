import Flutter
import UIKit

public class XueHuaNaviteClipboardPlugin: NSObject, FlutterPlugin, ClipboardHostApi {
    private var registrar: FlutterPluginRegistrar?
    private let changeMonitor = ClipboardChangeMonitor()

    public static func register(with registrar: FlutterPluginRegistrar) {
        let instance = XueHuaNaviteClipboardPlugin()
        instance.registrar = registrar
        registrar.publish(instance)
        ClipboardHostApiSetup.register(api: instance, registrar: registrar)
    }

    public func detachFromEngine(for registrar: FlutterPluginRegistrar) {
        try? stopClipboardListening()
        ClipboardHostApiSetup.unregister(api: self, registrar: registrar)
        self.registrar = nil
    }

    deinit {
        changeMonitor.stopListening()
    }

    // MARK: - Listening

    func startClipboardListening() throws {
        changeMonitor.startListening { [weak self] in
            self?.registrar
        }
    }

    func stopClipboardListening() throws {
        changeMonitor.stopListening()
    }

    // MARK: - ClipboardHostApi

    func writeItems(items: [WireClipboardItem], options: WireClipboardWriteOptions) throws -> Bool {
        return ClipboardWriteHandler.writeItems(items: items, options: options)
    }

    func readItems(options: WireClipboardReadOptions) throws -> [WireClipboardItem] {
        return ClipboardReadHandler.readItems(options: options)
    }

    func getMetadata(
        target: WireClipboardBufferTarget,
        detectPatterns: Bool
    ) async throws -> WireClipboardMetadata {
        return await ClipboardMetadataHandler.getMetadata(
            target: target,
            detectPatterns: detectPatterns
        )
    }

    func getChangeCount(target: WireClipboardBufferTarget) throws -> Int64 {
        let pb = PasteboardResolver.resolve(
            buffer: target.buffer,
            customName: target.customBufferName
        )
        return Int64(pb.changeCount)
    }

    func clear(target: WireClipboardBufferTarget) throws -> Bool {
        let pb = PasteboardResolver.resolve(
            buffer: target.buffer,
            customName: target.customBufferName
        )
        pb.items = []
        return true
    }

    func setPollingInterval(intervalMs _: Int64) throws {
        // iOS uses UIPasteboard.changedNotification and didBecomeActiveNotification.
    }
}
