cmake_minimum_required(VERSION 3.16)
project(BankCrownLedger CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# <================ Bank CrownLedger ================>
# Two apps over one shared logic module:
#   AtmManager  - console UI (no dependencies)
#   AtmRaylib   - raylib GUI (raylib found on system, or fetched automatically)

# ---- shared logic ----
add_library(atm_logic STATIC atm_logic.cpp)
target_include_directories(atm_logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# ---- console app ----
add_executable(AtmManager AtmManager.cpp)
target_link_libraries(AtmManager PRIVATE atm_logic)

# ---- raylib (system install first, else fetch and build) ----
find_package(raylib 4.0 QUIET)
if(NOT raylib_FOUND)
    message(STATUS "raylib not found - fetching 5.5 from GitHub")
    include(FetchContent)
    set(FETCHCONTENT_QUIET FALSE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

# ---- gui app ----
add_executable(AtmRaylib AtmRaylib.cpp)
target_link_libraries(AtmRaylib PRIVATE atm_logic raylib)
if(APPLE)
    target_link_libraries(AtmRaylib PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()

# ---- runtime files next to the binaries ----
# assets (font + sfx) and seed data (accounts, transactions, admin pin)
add_custom_command(TARGET AtmRaylib POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:AtmRaylib>/assets
    COMMENT "Copying assets")
foreach(DATA_FILE input.txt trans.txt Admin.txt)
    add_custom_command(TARGET AtmRaylib POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/${DATA_FILE} $<TARGET_FILE_DIR:AtmRaylib>/${DATA_FILE})
endforeach()
