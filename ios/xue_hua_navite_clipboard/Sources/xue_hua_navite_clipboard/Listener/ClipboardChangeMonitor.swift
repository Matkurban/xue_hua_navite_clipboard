import Flutter
import Foundation
import UIKit

final class ClipboardChangeMonitor {
    private var pasteboardChangedObserver: NSObjectProtocol?
    private var appActiveObserver: NSObjectProtocol?
    private var lastObservedChangeCount: Int = UIPasteboard.general.changeCount
    private var registrarProvider: (() -> FlutterPluginRegistrar?)?

    deinit {
        stopListening()
    }

    func startListening(registrarProvider: @escaping () -> FlutterPluginRegistrar?) {
        self.registrarProvider = registrarProvider
        guard pasteboardChangedObserver == nil else { return }
        lastObservedChangeCount = UIPasteboard.general.changeCount

        pasteboardChangedObserver = NotificationCenter.default.addObserver(
            forName: UIPasteboard.changedNotification,
            object: nil,
            queue: .main
        ) { [weak self] _ in
            self?.emitIfChanged()
        }

        appActiveObserver = NotificationCenter.default.addObserver(
            forName: UIApplication.didBecomeActiveNotification,
            object: nil,
            queue: .main
        ) { [weak self] _ in
            self?.emitIfChanged()
        }
    }

    func stopListening() {
        if let obs = pasteboardChangedObserver {
            NotificationCenter.default.removeObserver(obs)
            pasteboardChangedObserver = nil
        }
        if let obs = appActiveObserver {
            NotificationCenter.default.removeObserver(obs)
            appActiveObserver = nil
        }
        registrarProvider = nil
    }

    private func emitIfChanged() {
        let current = UIPasteboard.general.changeCount
        if current != lastObservedChangeCount {
            lastObservedChangeCount = current
            let nowMs = Int64(Date().timeIntervalSince1970 * 1000)
            guard let registrar = registrarProvider?(),
                  let flutterApi = ClipboardFlutterApiRegistrar.getInstance(registrar: registrar)
            else {
                return
            }
            try? flutterApi.onClipboardChanged(
                event: WireClipboardChangeEvent(
                    buffer: .general,
                    changeCount: Int64(current),
                    timestampMs: nowMs
                )
            )
        }
    }
}
