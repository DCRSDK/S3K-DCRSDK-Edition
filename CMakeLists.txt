cmake_minimum_required(VERSION 3.16)
project(s3k_c LANGUAGES C)
# Optimised unless asked otherwise: an unoptimised build may not keep to 60 frames a second.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# Match the Windows build script: every native module under src, with the
# inspector's main kept as its separate executable. CONFIGURE_DEPENDS notices
# new translations, so adding a zone cannot silently omit it from this target.
file(GLOB S3K_NATIVE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM S3K_NATIVE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")
add_library(s3k STATIC ${S3K_NATIVE_SOURCES})

target_include_directories(s3k PUBLIC include)
if(MSVC)
  target_compile_options(s3k PRIVATE /W4)
else()
  target_compile_options(s3k PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(s3k-inspect src/main.c)
target_link_libraries(s3k-inspect PRIVATE s3k)
if(WIN32)
  enable_language(RC)
  # The same sources and libraries as tools/build_win32.ps1.
  file(GLOB S3K_PAD_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/host/pads/*.c")
  add_executable(s3k-win32 WIN32 platform/win32/s3k_win32.c platform/win32/dcrsdk_pads.c
    ${S3K_PAD_SOURCES} platform/win32/dcrsdk.rc)
  target_include_directories(s3k-win32 PRIVATE platform/win32 host/pads)
  target_link_libraries(s3k-win32 PRIVATE s3k gdi32 user32 winmm dinput8 dxguid hid)
  # What the game reads beside itself: the button settings (never over the player's own) and the Sonic Jam layouts.
  add_custom_command(TARGET s3k-win32 POST_BUILD
    COMMAND ${CMAKE_COMMAND} "-DFROM=${CMAKE_CURRENT_SOURCE_DIR}" "-DTO=$<TARGET_FILE_DIR:s3k-win32>"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/copy_win32_files.cmake"
    VERBATIM)
endif()
if(NOT WIN32)
  target_link_libraries(s3k PUBLIC m)
endif()
