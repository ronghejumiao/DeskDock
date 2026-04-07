# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\DeskDock_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\DeskDock_autogen.dir\\ParseCache.txt"
  "DeskDock_autogen"
  "third_party\\framelesshelper\\src\\core\\CMakeFiles\\FramelessHelperCore_autogen.dir\\AutogenUsed.txt"
  "third_party\\framelesshelper\\src\\core\\CMakeFiles\\FramelessHelperCore_autogen.dir\\ParseCache.txt"
  "third_party\\framelesshelper\\src\\core\\FramelessHelperCore_autogen"
  "third_party\\framelesshelper\\src\\widgets\\CMakeFiles\\FramelessHelperWidgets_autogen.dir\\AutogenUsed.txt"
  "third_party\\framelesshelper\\src\\widgets\\CMakeFiles\\FramelessHelperWidgets_autogen.dir\\ParseCache.txt"
  "third_party\\framelesshelper\\src\\widgets\\FramelessHelperWidgets_autogen"
  )
endif()
