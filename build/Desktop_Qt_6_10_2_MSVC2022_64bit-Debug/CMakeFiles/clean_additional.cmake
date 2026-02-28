# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\LveQtSunum_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\LveQtSunum_autogen.dir\\ParseCache.txt"
  "LveQtSunum_autogen"
  )
endif()
