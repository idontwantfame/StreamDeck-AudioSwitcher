option(COMBINED_PLUGIN "Stage a manifest for both Windows and macOS" OFF)
set(PLUGIN_EXECUTABLE "sdaudioswitch${CMAKE_EXECUTABLE_SUFFIX}")
configure_file(
  manifest.json.cmake
  manifest.json
  NEWLINE_STYLE UNIX
)
if(NOT COMBINED_PLUGIN)
  set(manifest_path "${CMAKE_CURRENT_BINARY_DIR}/manifest.json")
  file(READ "${manifest_path}" manifest)
  if(WIN32)
    string(JSON manifest REMOVE "${manifest}" OS 1)
    string(JSON manifest REMOVE "${manifest}" CodePathMac)
  else()
    string(JSON manifest REMOVE "${manifest}" OS 0)
    string(JSON manifest REMOVE "${manifest}" CodePathWin)
  endif()
  file(WRITE "${manifest_path}" "${manifest}\n")
endif()

file(GLOB STATIC_FILES *.png)
install(
  FILES
  ${STATIC_FILES}
  ${CMAKE_CURRENT_BINARY_DIR}/manifest.json
  DESTINATION
  .
)
install(
  DIRECTORY
  propertyinspector
  DESTINATION
  .
)
