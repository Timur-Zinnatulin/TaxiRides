cmake_minimum_required(VERSION 3.20)

project(TaxiRides
    VERSION 1.0.0
    LANGUAGES CXX
)

if(QUERY_DEBUG)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(${PROJECT_NAME}_lib STATIC
    src/avg_distances.cpp
    src/file_reader.cpp
    src/interval_query.cpp
    src/utils.cpp
)

target_include_directories(${PROJECT_NAME}_lib
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(${PROJECT_NAME}_lib
    PUBLIC cxx_std_20
)
if(QUERY_DEBUG)
    target_compile_definitions(${PROJECT_NAME}_lib PUBLIC -DQUERY_DEBUG)
endif()

find_package(Arrow CONFIG REQUIRED)
find_package(Parquet CONFIG REQUIRED)
find_package(ArrowCompute CONFIG REQUIRED)
find_package(ArrowAcero CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME}_lib
    PUBLIC
        Arrow::arrow_shared
    PRIVATE
        Parquet::parquet_shared
        ArrowCompute::arrow_compute_shared
        ArrowAcero::arrow_acero_shared
)

if(MSVC)
    target_compile_options(${PROJECT_NAME}_lib PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME}_lib
        PRIVATE -Wall -Wextra -Wpedantic
    )
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE ${PROJECT_NAME}_lib
)

if(QUERY_DEBUG)
    target_compile_definitions(${PROJECT_NAME} PUBLIC -DQUERY_DEBUG)
endif()

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.8.1
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(Catch2)

    list(APPEND CMAKE_MODULE_PATH
        ${catch2_SOURCE_DIR}/extras
    )

    add_subdirectory(tests)
endif()
