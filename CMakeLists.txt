cmake_minimum_required(VERSION 3.20)
project(StudytomyVideo LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib nlohmann_json)
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)

add_library(studytomy_core STATIC
    engine/core/json_loader.cpp
    engine/animation/timeline.cpp
)
target_include_directories(studytomy_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(studytomy_core PUBLIC nlohmann_json::nlohmann_json)
if(MSVC)
    target_compile_options(studytomy_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(studytomy_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(renderer
    engine/main.cpp
    engine/scene_renderer.cpp
    engine/typography/text_block.cpp
    engine/graphics/primitives.cpp
    engine/graphics/particles.cpp
    engine/components/common/title_scene.cpp
    engine/components/common/practice_question.cpp
    engine/components/common/misconception_scene.cpp
    engine/components/mathematics/angle_scene.cpp
    engine/components/mathematics/number_line.cpp
    engine/components/mathematics/fraction_scene.cpp
    engine/components/mathematics/graph_scene.cpp
    engine/components/mathematics/bar_chart_scene.cpp
    engine/components/biology/circulatory_scene.cpp
    engine/components/biology/blood_vessels_scene.cpp
    engine/components/biology/animal_circulation_scene.cpp
)
target_include_directories(renderer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(renderer PRIVATE STUDYTOMY_LOGO="${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/Logo-03.png")
target_link_libraries(renderer PRIVATE studytomy_core raylib nlohmann_json::nlohmann_json)
if(MSVC)
    target_compile_options(renderer PRIVATE /W4 /utf-8)
else()
    target_compile_options(renderer PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(test_engine
    tests/cpp/test_engine.cpp
)
target_include_directories(test_engine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_engine PRIVATE studytomy_core nlohmann_json::nlohmann_json)
if(MSVC)
    target_compile_options(test_engine PRIVATE /W4 /utf-8)
else()
    target_compile_options(test_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME engine_unit_tests COMMAND test_engine)
