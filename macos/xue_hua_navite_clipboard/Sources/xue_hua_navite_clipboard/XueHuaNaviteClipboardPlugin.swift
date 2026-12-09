import Cocoa
import FlutterMacOS

public class XueHuaNaviteClipboardPlugin: NSObject, FlutterPlugin,
    FlutterAppLifecycleDelegate, ClipboardHostApi
{
    private var registrar: FlutterPluginRegistrar?
    private let pollingMonitor = ClipboardPollingMonitor()

    public static func register(with registrar: FlutterPluginRegistrar) {
        let instance = XueHuaNaviteClipboardPlugin()
        instance.registrar = registrar
        registrar.addApplicationDelegate(instance)
        ClipboardHostApiSetup.register(api: instance, registrar: registrar)
    }

    public func handleWillTerminate(_: Notification) {
        pollingMonitor.stopListening()
        if let registrar = registrar {
            ClipboardHostApiSetup.unregister(api: self, registrar: registrar)
            self.registrar = nil
        }
    }

    deinit {
        pollingMonitor.stopListening()
    }

    // MARK: - Listening

    func startClipboardListening() throws {
        pollingMonitor.startListening { [weak self] in
            self?.registrar
        }
    }

    func stopClipboardListening() throws {
        pollingMonitor.stopListening()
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
        return ClipboardMetadataHandler.getMetadata(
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
        pb.clearContents()
        return true
    }

    func setPollingInterval(intervalMs: Int64) throws {
        pollingMonitor.setPollingInterval(intervalMs: intervalMs)
    }
}
