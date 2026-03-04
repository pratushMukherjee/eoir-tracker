# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
# Prevent overriding parent project compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Helper function to add test executables
function(add_eoir_test TEST_NAME)
    add_executable(${TEST_NAME} ${TEST_NAME}.cpp)
    target_link_libraries(${TEST_NAME} PRIVATE eoir_core GTest::gtest_main)
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endfunction()

add_eoir_test(test_matrix)
add_eoir_test(test_ring_buffer)
add_eoir_test(test_thread_pool)
add_eoir_test(test_ir_scene)
add_eoir_test(test_detector)
add_eoir_test(test_kalman_filter)
add_eoir_test(test_tracker)
add_eoir_test(test_classifier)
add_eoir_test(test_pipeline)
