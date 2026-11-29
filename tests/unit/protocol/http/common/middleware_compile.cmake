if(MSVC_COMPILER)
  set(args /nologo /std:c++20 /EHsc /c "/I${SOURCE_ROOT}/include"
      "/DDOBA_COMPILE_CASE=${CASE}" "${CMAKE_CURRENT_LIST_DIR}/middleware_compile_probe.cpp"
      "/Fo${OUTPUT_DIR}/middleware-${CASE}.obj")
else()
  set(args -std=c++20 -pthread -c "-I${SOURCE_ROOT}/include"
      "-DDOBA_COMPILE_CASE=${CASE}" "${CMAKE_CURRENT_LIST_DIR}/middleware_compile_probe.cpp"
      -o "${OUTPUT_DIR}/middleware-${CASE}.o")
endif()
execute_process(COMMAND "${COMPILER}" ${args}
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(CASE EQUAL 0)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "Valid middleware rejected: ${output}${error}")
  endif()
elseif(result EQUAL 0 OR NOT "${output}${error}" MATCHES "${EXPECTED}")
  message(FATAL_ERROR "Expected rejection '${EXPECTED}': ${output}${error}")
endif()
