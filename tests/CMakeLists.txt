add_executable(unit_tests
    test_utils.cpp
)

target_link_libraries(unit_tests
    PRIVATE
        ${PROJECT_NAME}_lib
        Catch2::Catch2WithMain
)

include(Catch)

catch_discover_tests(unit_tests)
