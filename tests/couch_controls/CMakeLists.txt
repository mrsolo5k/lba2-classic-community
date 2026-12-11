# Host test for couch controls' mode choice (SOURCES/COUCHCTRL_MATH.H). Header-only: no
# engine sources to link, runs anywhere with no retail data.
add_executable(test_couch_math test_couch_math.cpp)

target_include_directories(test_couch_math PRIVATE
    ${CMAKE_SOURCE_DIR}/SOURCES     # COUCHCTRL_MATH.H
    ${CMAKE_SOURCE_DIR}/LIB386/H    # SYSTEM/ADELINE_TYPES.H (S32)
    ${CMAKE_SOURCE_DIR}/tests       # test_harness.h
)
target_compile_definitions(test_couch_math PRIVATE
    "TEST_SOURCE_ROOT=\"${CMAKE_SOURCE_DIR}/\""
)
set_target_properties(test_couch_math PROPERTIES CXX_STANDARD 11)

add_test(NAME test_couch_math COMMAND test_couch_math)
register_host_test(test_couch_math)
