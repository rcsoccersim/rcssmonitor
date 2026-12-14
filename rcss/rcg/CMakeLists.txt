
add_library(rcssrcg SHARED
  simdjson/simdjson.cpp
  handler.cpp
  line_parser.cpp
  parser.cpp
  parser_v1.cpp
  parser_v2.cpp
  parser_v3.cpp
  parser_v4.cpp
  parser_simdjson.cpp
  util.cpp
  types.cpp
  )

target_include_directories(rcssrcg
  PUBLIC
#  ${Boost_INCLUDE_DIRS}
  PRIVATE
  ${PROJECT_SOURCE_DIR}
  ${PROJECT_BINARY_DIR}
  )

# the parsers use std::thread
find_package(Threads REQUIRED)
target_link_libraries(rcssrcg
  PRIVATE
  Threads::Threads
  )

target_compile_options(rcssrcg
  PRIVATE
  -W -Wall
  )


set_target_properties(rcssrcg PROPERTIES
  VERSION 20.0.0
  SOVERSION 20
  )

# Windows has no RPATH: the DLL is put beside rcssmonitor.exe, so that it
# starts from the build directory (docs/plan/2026-12-12-00_windows-wsl2.md,
# D12; Windows is not supported)
if(WIN32)
  set_target_properties(rcssrcg PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
    )
endif()

install(TARGETS rcssrcg LIBRARY
  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  COMPONENT Libraries
  PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
  )

install(FILES
  handler.h
  parser.h
  parser_v1.h
  parser_v2.h
  parser_v3.h
  parser_v4.h
  parser_simdjson.h
  types.h
  util.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rcss/rcg
  )
