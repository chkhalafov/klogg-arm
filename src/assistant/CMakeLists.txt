add_library(
  klogg_assistant STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/acpclient.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/agentcommand.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logtools.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logtoolsserver.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/mcpbridge.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/chatstore.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/mcpservers.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/acpclient.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/agentcommand.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logtools.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logtoolsserver.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mcpbridge.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/chatstore.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mcpservers.cpp
)

set_target_properties(klogg_assistant PROPERTIES AUTOMOC ON)

if(KLOGG_USE_LTO)
  set_property(TARGET klogg_assistant PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

target_include_directories(klogg_assistant PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(
  klogg_assistant
  PUBLIC project_options
         project_warnings
         klogg_logdata
         klogg_logging
         klogg_regex
         klogg_utils
         klogg_version
         Qt${QT_VERSION_MAJOR}::Concurrent
         Qt${QT_VERSION_MAJOR}::Network
)
