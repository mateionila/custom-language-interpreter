execute_process(
    COMMAND "${CUSTOM_LANG_EXECUTABLE}" "${SOURCE_FILE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)

if(NOT result EQUAL 0)
    message(FATAL_ERROR "CLI returned ${result}: ${error}")
endif()

if(NOT output STREQUAL "")
    message(FATAL_ERROR "Unexpected CLI output: ${output}")
endif()
