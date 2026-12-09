#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_STORED_CLIPBOARD_PAYLOAD_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_STORED_CLIPBOARD_PAYLOAD_H_

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace xue_hua_navite_clipboard {

struct StoredClipboardPayload {
  std::map<std::string, std::vector<uint8_t>> target_bytes;
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_STORED_CLIPBOARD_PAYLOAD_H_
