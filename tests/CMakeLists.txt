add_executable(unit_tests
    test_utils.cpp
    test_interval_query.cpp
    test_avg_distances.cpp
)

target_link_libraries(unit_tests
    PRIVATE
        ${PROJECT_NAME}_lib
        Catch2::Catch2WithMain
)

include(Catch)

catch_discover_tests(unit_tests)
