import Cocoa
import FlutterMacOS

final class ClipboardPollingMonitor {
    private var pollingTimer: DispatchSourceTimer?
    private var pollingIntervalMs: Int = 500
    private var isListening: Bool = false
    private var lastObservedChangeCount: Int = NSPasteboard.general.changeCount
    private var registrarProvider: (() -> FlutterPluginRegistrar?)?

    deinit {
        stopListening()
    }

    func startListening(registrarProvider: @escaping () -> FlutterPluginRegistrar?) {
        self.registrarProvider = registrarProvider
        isListening = true
        startPollingTimer()
    }

    func stopListening() {
        isListening = false
        stopPollingTimer()
        registrarProvider = nil
    }

    func setPollingInterval(intervalMs: Int64) {
        if intervalMs >= 100 {
            pollingIntervalMs = Int(intervalMs)
            if isListening {
                startPollingTimer()
            }
        }
    }

    private func startPollingTimer() {
        stopPollingTimer()
        lastObservedChangeCount = NSPasteboard.general.changeCount

        let timer = DispatchSource.makeTimerSource(queue: .main)
        timer.schedule(
            deadline: .now() + .milliseconds(pollingIntervalMs),
            repeating: .milliseconds(pollingIntervalMs)
        )
        timer.setEventHandler { [weak self] in
            guard let self = self else { return }
            let current = NSPasteboard.general.changeCount
            if current != self.lastObservedChangeCount {
                self.lastObservedChangeCount = current
                let nowMs = Int64(Date().timeIntervalSince1970 * 1000)
                guard let registrar = self.registrarProvider?(),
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
        pollingTimer = timer
        timer.resume()
    }

    private func stopPollingTimer() {
        pollingTimer?.cancel()
        pollingTimer = nil
    }
}
