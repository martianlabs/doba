if(NOT CASE MATCHES "^[0-5]$")
  message(FATAL_ERROR "Unknown middleware compile case: ${CASE}")
endif()
if(MSVC_COMPILER)
  set(args /nologo /std:c++20 /EHsc /c "/I${SOURCE_ROOT}/include"
      "/DDOBA_COMPILE_CASE=${CASE}"
        "${CMAKE_CURRENT_LIST_DIR}/middleware_compile_probe.cpp")
  set(output_option "/Fo${OUTPUT_DIR}/middleware-${CASE}.obj")
  set(valid_option /DDOBA_COMPILE_ALLOW=1)
else()
  set(args -std=c++20 -pthread -c "-I${SOURCE_ROOT}/include"
      "-DDOBA_COMPILE_CASE=${CASE}"
        "${CMAKE_CURRENT_LIST_DIR}/middleware_compile_probe.cpp")
  set(output_option -o "${OUTPUT_DIR}/middleware-${CASE}.o")
  set(valid_option -DDOBA_COMPILE_ALLOW=1)
endif()
if(NOT CASE EQUAL 0)
  execute_process(COMMAND "${COMPILER}" ${args} ${valid_option} ${output_option}
    RESULT_VARIABLE valid_result OUTPUT_VARIABLE valid_output ERROR_VARIABLE
      valid_error)
  if(NOT valid_result STREQUAL "0")
    message(FATAL_ERROR "Valid counterpart ${CASE} rejected: ${valid_result}:"
      " ${valid_output}${valid_error}")
  endif()
endif()
execute_process(COMMAND "${COMPILER}" ${args} ${output_option}
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(CASE EQUAL 0)
  if(NOT result STREQUAL "0")
    message(FATAL_ERROR
      "Valid middleware rejected: ${result}: ${output}${error}")
  endif()
else()
  # Process crashes/launch errors and abnormal compiler exits are not type
  # rejections.
  if(MSVC_COMPILER)
    set(rejection_exit "^[12]$")
  else()
    set(rejection_exit "^1$")
  endif()
  string(CONCAT compiler_crash
    "[Ii]nternal compiler error|[Ii]nternal compiler failure|"
    "[Ss]tack dump|fatal error C1001")
  if(NOT result MATCHES "${rejection_exit}" OR
     "${output}${error}" MATCHES "${compiler_crash}")
    message(FATAL_ERROR "Compiler did not report a normal rejection: "
      "${result}: ${output}${error}")
  endif()
  if(NOT "${output}${error}" MATCHES "${EXPECTED}")
    message(FATAL_ERROR "Expected rejection '${EXPECTED}': ${output}${error}")
  endif()
endif()
