cmake_minimum_required(VERSION 3.20)

project(speedhook LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static-libgcc -static-libstdc++")
endif()

include(FetchContent)

FetchContent_Declare(
    minhook
    GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
    GIT_TAG master
)

FetchContent_MakeAvailable(minhook)

add_library(speedhook SHARED
    src/dllmain.cpp
)

target_link_libraries(speedhook PRIVATE minhook)

if(WIN32)
    target_compile_definitions(speedhook PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

set_target_properties(speedhook PROPERTIES
    PREFIX ""
    OUTPUT_NAME "speedhook"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

add_executable(launcher
    src/launcher.cpp
)

if(WIN32)
    target_link_libraries(launcher PRIVATE 
        psapi
        kernel32
        user32
        ole32
        shlwapi
    )
endif()

set_target_properties(launcher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

add_custom_command(TARGET speedhook POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:speedhook>
        $<TARGET_FILE_DIR:launcher>
    COMMENT "Copying speedhook.dll to launcher directory"
)

message(STATUS "=== SpeedHook Project ===")
message(STATUS "DLL output: ${CMAKE_BINARY_DIR}/bin/speedhook.dll")
message(STATUS "Launcher output: ${CMAKE_BINARY_DIR}/bin/launcher.exe")
message(STATUS "==========================")