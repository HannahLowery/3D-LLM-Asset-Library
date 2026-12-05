# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "AssetEngine/AssetEngine_autogen"
  "AssetEngine/CMakeFiles/AssetEngine_autogen.dir/AutogenUsed.txt"
  "AssetEngine/CMakeFiles/AssetEngine_autogen.dir/ParseCache.txt"
  "CMakeFiles/appQT_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/appQT_autogen.dir/ParseCache.txt"
  "appQT_autogen"
  )
endif()
