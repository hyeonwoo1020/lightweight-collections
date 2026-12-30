# An abort is a system-level failure to CTest even with WILL_FAIL.
execute_process(COMMAND "${PROGRAM}" "${CASE}" RESULT_VARIABLE result ERROR_VARIABLE diagnostic)
string(FIND "${diagnostic}" "lwc check failed: ${CONDITION}" position)
if(result STREQUAL "0" OR position EQUAL -1)
    message(FATAL_ERROR "${CASE} expected assertion '${CONDITION}', got ${result}\n${diagnostic}")
endif()
