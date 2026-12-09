@TestOn('browser')
library;

import 'package:flutter_test/flutter_test.dart';
import 'package:web/web.dart' as web;
import 'package:xue_hua_navite_clipboard/xue_hua_navite_clipboard.dart';
import 'package:xue_hua_navite_clipboard/xue_hua_navite_clipboard_web.dart';

void main() {
  test(
    'paste event does not trigger onClipboardChanged or increment changeCount',
    () async {
      final backend = XueHuaNaviteClipboardWeb();
      final events = <ClipboardChangeEvent>[];
      final sub = backend.onClipboardChanged.listen(events.add);

      final initialCount = await backend.getChangeCount();

      // Dispatching paste must NOT increment changeCount or emit an event.
      web.window.document.dispatchEvent(web.Event('paste'));
      await Future<void>.delayed(Duration.zero);
      expect(await backend.getChangeCount(), initialCount);
      expect(events, isEmpty);

      // Dispatching copy and cut MUST increment changeCount and emit events.
      web.window.document.dispatchEvent(web.Event('copy'));
      web.window.document.dispatchEvent(web.Event('cut'));
      await Future<void>.delayed(Duration.zero);
      expect(await backend.getChangeCount(), initialCount + 2);
      expect(events.length, 2);

      await sub.cancel();
    },
  );
}
