# Host test for stick steering's angle arithmetic (SOURCES/STICKSTEER_MATH.H). Header-only: no
# engine sources to link, runs anywhere with no retail data.
add_executable(test_stick_steer_math test_stick_steer_math.cpp)

target_include_directories(test_stick_steer_math PRIVATE
    ${CMAKE_SOURCE_DIR}/SOURCES     # STICKSTEER_MATH.H, FOLLOWCAM_MATH.H
    ${CMAKE_SOURCE_DIR}/LIB386/H    # SYSTEM/ADELINE_TYPES.H (S32)
    ${CMAKE_SOURCE_DIR}/tests       # test_harness.h
)
target_compile_definitions(test_stick_steer_math PRIVATE
    "TEST_SOURCE_ROOT=\"${CMAKE_SOURCE_DIR}/\""
)
set_target_properties(test_stick_steer_math PROPERTIES CXX_STANDARD 11)

add_test(NAME test_stick_steer_math COMMAND test_stick_steer_math)
register_host_test(test_stick_steer_math)
