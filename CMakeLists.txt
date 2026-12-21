cmake_minimum_required(VERSION 3.16)
project(PlantsVsZombies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fetch raylib 5.5 if not already installed on the system
find_package(raylib 5.0 QUIET)
if(NOT raylib_FOUND)
    include(FetchContent)
    set(FETCHCONTENT_QUIET FALSE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(PlantsVsZombies
    src/main.cpp
    src/tool.cpp
    src/map.cpp
    src/menubar.cpp
    src/zombie.cpp
    src/plant.cpp
    src/states.cpp
)

target_include_directories(PlantsVsZombies PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(PlantsVsZombies PRIVATE raylib)

# Hide the console window on Windows Release builds (keep console on Debug if desired)
if(WIN32)
    target_link_libraries(PlantsVsZombies PRIVATE winmm gdi32 opengl32)
    if(MSVC)
        target_compile_options(PlantsVsZombies PRIVATE /W4 /utf-8)
        set_target_properties(PlantsVsZombies PROPERTIES
            WIN32_EXECUTABLE $<CONFIG:Release>
            VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:PlantsVsZombies>
        )
        if(CMAKE_BUILD_TYPE STREQUAL "Release")
            set_target_properties(PlantsVsZombies PROPERTIES LINK_FLAGS "/ENTRY:mainCRTStartup")
        endif()
        target_link_options(PlantsVsZombies PRIVATE $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>)
    else()
        target_compile_options(PlantsVsZombies PRIVATE -Wall -Wextra)
        target_link_options(PlantsVsZombies PRIVATE $<$<CONFIG:Release>:-mwindows> -static-libgcc -static-libstdc++)
    endif()
else()
    target_compile_options(PlantsVsZombies PRIVATE -Wall -Wextra)
endif()

# Copy resources and source/data next to the built executable
add_custom_command(TARGET PlantsVsZombies POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/resources
        $<TARGET_FILE_DIR:PlantsVsZombies>/resources
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/source/data
        $<TARGET_FILE_DIR:PlantsVsZombies>/source/data
    COMMENT "Copying game assets and level data next to executable"
)
