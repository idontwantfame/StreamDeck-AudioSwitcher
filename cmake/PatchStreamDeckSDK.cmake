# The pinned SDK assumes older feature-test values imply MSVC's private
# std::_Basic_format_string. Apple libc++ also reports such values. Use the
# SDK's existing fmt backend on macOS, including for SDK headers in the plugin.
set(header "StreamDeckSDK/ESDFormat.h")
file(READ "${header}" original)
string(REPLACE "#ifdef __cpp_lib_format"
  "#if defined(__cpp_lib_format) && !defined(__APPLE__)"
  patched "${original}")
if(NOT original STREQUAL patched)
  file(WRITE "${header}" "${patched}")
endif()
# The SDK only passes the Stream Deck +'s dial events from its beta on to the plugin - dialRotate, and dialPress,
# which Stream Deck 6.1 replaced with dialDown and dialUp - and has no newer version that passes the rest. This
# adds DialDownForAction and TouchTapForAction to its plugin base class, and passes the dialDown and touchTap events
# on to them, for the volume dial. Running it again changes nothing, and it fails rather than building without them
# if the SDK's code it hooks into ever moves.

function(patch_file file anchor replacement)
  file(READ "${file}" content)
  if(content MATCHES "DialDownForAction")
    return()
  endif()
  string(FIND "${content}" "${anchor}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "Can't patch ${file}: \"${anchor}\" not found - has the Stream Deck SDK changed?")
  endif()
  string(REPLACE "${anchor}" "${replacement}" content "${content}")
  file(WRITE "${file}" "${content}")
  message(STATUS "Patched ${file} for the dialDown and touchTap events")
endfunction()

set(handler_parameters [[
    const std::string& inAction,
    const std::string& inContext,
    const nlohmann::json& inPayload,
    const std::string& inDeviceID) {
  }
]])

patch_file(
  "StreamDeckSDK/ESDBasePlugin.h"
  "  virtual void WillAppearForAction("
  "  virtual void DialDownForAction(\n${handler_parameters}\n  virtual void TouchTapForAction(\n${handler_parameters}\n  virtual void WillAppearForAction("
)

patch_file(
  "StreamDeckSDK/ESDConnectionManager.cpp"
  "mPlugin->DialRotateForAction(action, context, payload, deviceID);"
  [[mPlugin->DialRotateForAction(action, context, payload, deviceID);
      } else if (event == "dialDown") {
        mPlugin->DialDownForAction(action, context, payload, deviceID);
      } else if (event == kESDSDKEventTouchTap) {
        mPlugin->TouchTapForAction(action, context, payload, deviceID);]]
)
