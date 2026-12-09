## 1.2.1

* fix ios and macos build error

## 1.2.0

* fix(web): remove DOM `paste` event listener (keeping `copy` and `cut` only) so pasting no longer emits false change events or breaks sensitive-data expiration clearing, and catch async errors inside the expiration timer callback.
* fix(android): eliminate shared cache filename collisions via monotonic sequence numbering (`ClipboardShareFileStore`) and prune stale cache files on write/clear; preserve secondary RTF/URI payloads in composite items; prevent `readItems` from polluting `plainText`, throwing NPE on null shared-file text, or eagerly reading unrequested custom `content://` streams; remove `manager.primaryClip` access from `getMetadata()` to avoid Android 12+ paste toasts; synchronize `changeCounter` with `lastObservedTimestamp` (`ClipboardChangeTracker`) to stop duplicate events and broken expiration checks.
* fix(ios): remove `pb.urls` overwrite in pure-file `writeItems` so `.localOnly`, `.expirationDate`, and privacy markers are preserved; keep multi-file write order intact and apply privacy markers to every file item; remove `pb.urls` read from `getMetadata()` to prevent iOS 16+ paste permission prompts; capture named `UIPasteboard` strongly during async `detectPatterns`.
* fix(macos): honor `localOnly` / `isSensitive` via `prepareForNewContents(with: .currentHostOnly)` and preserve privacy markers for pure-file writes; merge the first file URL into the primary `NSPasteboardItem` for composite items; restrict clipboard-level custom format fallback in `readItems` to index 0; register `FlutterAppLifecycleDelegate` (`handleWillTerminate`) to stop polling and unregister `ClipboardHostApiSetup` on app exit.
* fix(windows): detect all-zero alpha 32bpp `HBITMAP` screenshots in `ConvertHBitmapToPng` and encode with `PixelFormat32bppRGB`; bound wide-string reads with `GlobalSize` + `wcsnlen` and fix `GlobalUnlock` leaks in `ReadItems`; include `CF_DIBV5` in `GetMetadata` `hasImage`; unregister `ClipboardHostApi` in `~XueHuaNaviteClipboardPlugin()`.
* fix(linux): track synchronous internal writes/clears and deduplicate GTK `owner-change` signals in `ClipboardChangeTracker` so `getChangeCount()` works even without Dart listeners; percent-encode file paths with `g_filename_to_uri`; write `x-kde-passwordManagerHint` = `"secret"` when `isSensitive` is enabled; stop flagging non-file `text/uri-list` URLs as `hasFiles = true` in `handle_get_metadata`.
* refactor(native): split all five native platforms (Android, iOS, macOS, Windows, Linux) into layered modules (constants/models/storage/utils/handlers/listener) adhering strictly to One-Type-Per-File, and update Windows/Linux `CMakeLists.txt` (`PLUGIN_SOURCES` and private include directories).
* test: add unit tests covering expiration timer error handling, Web DOM `paste` non-triggering, Android cache store deduplication/pruning, monotonic change tracking, and privacy-safe metadata probing; verified with `dart analyze`, `flutter test`, Android Gradle Kotlin compile + unit tests, and Homebrew Clang 23 (`-std=c++17 -Wall -Wextra -Werror`) compilation for Windows and Linux.

## 1.1.1

* fix(ios, macos): prevent `dlsym: symbol not found` runtime crashes on iOS TestFlight / Xcode Archive (and macOS Archive) where Xcode's default `STRIP_STYLE = all` strips statically linked Objective-C trampoline symbols (`*_objc_gen/*.m`) from `Runner`.
* feat(ios, macos): bundle generated Objective-C trampolines as a dedicated Dart Native Code Asset (`hook/build.dart` -> `xue_hua_navite_clipboard_objc_gen.dylib`) bound via `@ffi.DefaultAsset`, and remove duplicate static compilation from iOS/macOS `Package.swift` and `.podspec` — zero host-app configuration required.

## 1.1.0

* refactor: replace `plugin_platform_interface` and manual `MethodChannel`/`EventChannel` plumbing with **Pigeon 30.0.4** across Dart, Android (Kotlin + JNI Native Interop), iOS/macOS (Swift + Objective-C FFI Native Interop), Windows (C++), and Linux (C++/GObject).
* feat: redesign internal platform communication schema (`pigeons/clipboard_api.dart`) with strongly typed wire DTOs (`WireClipboardBufferTarget`, `WireClipboardItem`, `WireClipboardWriteOptions`, `WireClipboardReadOptions`, `WireClipboardMetadata`, `WireClipboardChangeEvent`) and on-demand `@FlutterApi()` change event lifecycle (`startClipboardListening` / `stopClipboardListening`).
* refactor: replace `XueHuaNaviteClipboardPlatform` / `MethodChannelXueHuaNaviteClipboard` with internal `ClipboardBackend` and `PigeonClipboardBackend`, updating `XueHuaNaviteClipboardWeb` registration while preserving the full `XueHuaNaviteClipboard` public API and models unchanged.
* test & build: verified `flutter analyze`, unit tests (Dart & Android), full builds across Android APK, iOS (`--no-codesign`), macOS, and Web, plus clean `clang++` (`-Wall -Wextra -Werror` on plugin sources, `-Wall -Werror` on generated bindings) verification for Windows and Linux.

## 1.0.9

* test(ios): 补全 example integration_test / test_driver，analyze 与四模拟器验收通过

## 1.0.8

* fix Android: writing file paths to the clipboard no longer uses `file://` URIs (FileUriExposedException on API 24+); serve via `FileProvider` / content URI with grant flags so cross-app paste works
* test: Android emulator example UI driver on API 28/30/34/36 — clear/text/chinese/html/rtf/png/color/custom/files/monitor + API parity all pass

## 1.0.7

* fix macOS: custom binary formats (MIME/UTI) were dropped after writeObjects — re-declare via addTypes/setData so readCustomData roundtrips
* fix macOS/iOS: nested customFormats map cast no longer silently fails (Flutter delivers [AnyHashable:Any] / NSDictionary)
* fix iOS: multi-file write now emits one pasteboard item per path and reinforces via UIPasteboard.urls
* fix iOS: readItems no longer leaks pasteboard-level string/url across items; file URLs parse from URL/String/Data; hasFiles detects file URLs via pb.urls
* test: macOS + iOS simulator example UI driver (integration_test) — clear/text/chinese/sensitive/html/rtf/png/color/custom/files/metadata/listener + API parity all pass

## 1.0.6

* Windows: full example UI driver verification (integration_test) - clear/text/chinese/sensitive/html/rtf/png/color/custom/files/metadata/listener all pass
* test: switch example UI driver to `material_ui` (no deprecated flutter/material)
* test: API parity smoke covers markdown and URI roundtrips on Windows

## 1.0.5

* example: add ValueKeys, Chinese/Files write actions for UI automation
* example: add integration_test UI driver covering clear/text/html/rtf/png/color/custom/files/listener
* fix Linux CMake: set DOWNLOAD_EXTRACT_TIMESTAMP for googletest FetchContent

## 1.0.4

* fix Windows: write CF_DIB alongside PNG so Paint/Office can paste images
* fix Windows: safely read CF_DIB / CF_DIBV5 / CF_BITMAP (screenshot no longer crashes example on launch)
* example: migrate to standalone `material_ui` package

## 1.0.3

* fix Linux build with CMake 4 by bumping googletest to v1.15.2

## 1.0.2

* fix Windows build with Visual Studio 2026 / CMake 4 by bumping googletest to v1.15.2

## 1.0.1

* set minum flutter sdk to `3.47` version
* fix ios build error

## 1.0.0

* impl plugin
