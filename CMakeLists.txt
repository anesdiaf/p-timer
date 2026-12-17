cmake_minimum_required(VERSION 3.14)
project(p_timer C)

include(FetchContent)
FetchContent_Declare(cui
    GIT_REPOSITORY https://github.com/yappologistic/CUI.git
    GIT_TAG v1.5.0)
FetchContent_MakeAvailable(cui)

set(P_TIMER_SOURCES
    src/main.c
    src/app.c
    src/alarm.c
    src/settings.c
    src/tasks.c
    src/paths.c
    src/ui.c
    src/ui_timers.c
    src/ui_health.c
    src/ui_tasks.c
    src/ui_settings.c
)

if(WIN32)
    list(APPEND P_TIMER_SOURCES src/platform_win32.c)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND P_TIMER_SOURCES src/platform_x11.c)
else()
    list(APPEND P_TIMER_SOURCES src/platform_stub.c)
endif()

add_executable(p_timer ${P_TIMER_SOURCES})
target_link_libraries(p_timer PRIVATE cui::cui)
cui_app_target(p_timer)

if(WIN32)
    target_sources(p_timer PRIVATE app.rc)
    target_link_libraries(p_timer PRIVATE winmm shell32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(X11 REQUIRED)
    target_link_libraries(p_timer PRIVATE ${X11_LIBRARIES})
endif()

# Keep the sound files and the icon beside the executable.
add_custom_command(TARGET p_timer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:p_timer>/assets)
