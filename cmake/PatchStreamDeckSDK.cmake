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
