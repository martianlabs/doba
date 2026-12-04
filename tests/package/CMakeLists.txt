cmake_minimum_required(
  VERSION 3.20
)

project(
  doba_package_consumer
  LANGUAGES CXX
)

option(
  DOBA_PACKAGE_USE_SOURCE
  "Consume doba with add_subdirectory"
  OFF
)
option(
  DOBA_PACKAGE_USE_TLS
  "Consume the doba TLS target"
  OFF
)
if(DOBA_PACKAGE_USE_TLS AND DOBA_PACKAGE_USE_SOURCE)
  set(DOBA_ENABLE_TLS ON CACHE BOOL "Enable TLS support" FORCE)
endif()

if(
  DOBA_PACKAGE_USE_SOURCE
)
  include(
    CTest
  )
  if(
    NOT DOBA_SOURCE_DIR
  )
    message(
      FATAL_ERROR
      "DOBA_SOURCE_DIR is required when DOBA_PACKAGE_USE_SOURCE is enabled"
    )
  endif()
  add_subdirectory(
    "${DOBA_SOURCE_DIR}"
    doba
  )
  if(
    TARGET hello_world OR
    TARGET doba_unit_tests OR
    TARGET doba_integration_tests
  )
    message(
      FATAL_ERROR
      "doba added examples or tests to its parent project"
    )
  endif()
else()
  if(DOBA_PACKAGE_USE_TLS)
    find_package(doba CONFIG REQUIRED COMPONENTS TLS)
  else()
    find_package(doba CONFIG REQUIRED)
  endif()
endif()

if(NOT DOBA_PACKAGE_USE_TLS AND NOT DOBA_PACKAGE_USE_SOURCE AND
    TARGET martianlabs::doba_tls)
  message(FATAL_ERROR "Plain consumers must not import the TLS target")
endif()

add_executable(
  doba_package_consumer
  "${CMAKE_CURRENT_LIST_DIR}/protocol/http/v11/server_tests.cpp"
)
target_link_libraries(
  doba_package_consumer
  PRIVATE
  martianlabs::doba
)

# Each public entry header gets a translation unit with no preceding includes.
# Generate these in the build tree so no extra test category is needed.
set(_public_headers contracts.h http_server.h platform.h server.h version.h
  common/hash_map.h common/hash_set.h common/reader.h common/filesystem.h
  protocol/http/v11/static_file_server.h)
if(DOBA_PACKAGE_USE_TLS)
  list(APPEND _public_headers https_server.h transport/tls.h
    transport/tls_configuration.h transport/tls_policies.h)
endif()
set(_header_sources)
foreach(_header IN LISTS _public_headers)
  string(REPLACE "/" "_" _stem "${_header}")
  set(_source "${CMAKE_CURRENT_BINARY_DIR}/headers/${_stem}.cpp")
  file(GENERATE OUTPUT "${_source}" CONTENT "#include \"${_header}\"\n")
  list(APPEND _header_sources "${_source}")
endforeach()
add_library(doba_package_headers OBJECT ${_header_sources})
if(DOBA_PACKAGE_USE_TLS)
  target_link_libraries(doba_package_headers PRIVATE martianlabs::doba_tls)
else()
  target_link_libraries(doba_package_headers PRIVATE martianlabs::doba)
endif()

if(DOBA_PACKAGE_USE_TLS)
  add_executable(doba_tls_consumer tls_consumer.cpp)
  target_link_libraries(doba_tls_consumer PRIVATE martianlabs::doba_tls)
endif()
