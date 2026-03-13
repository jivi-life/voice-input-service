cmake_minimum_required(VERSION 3.12)
project(VoiceInputService LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O3 -Wno-format-truncation")

# 헤더 파일 경로 설정
include_directories(src/include)
include_directories(/usr/include/SDL2)
include_directories(/usr/local/include)
include_directories(/opt/jivi/include)

set(JIVI_PREFIX "/opt/jivi")
set(SDBUS_INCLUDE_DIRS "${JIVI_PREFIX}/include" "${JIVI_PREFIX}/include/sdbus-c++")
set(SDBUS_LIBRARY "${JIVI_PREFIX}/lib/libsdbus-c++.so")
include_directories(${SDBUS_INCLUDE_DIRS})

# 라이브러리 찾기
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(GPIOD REQUIRED libgpiod)
find_package(Threads REQUIRED)

# 실행 파일 생성
add_executable(VoiceInputService
    src/main.cpp
    src/VoiceInputService.cpp
    src/include/common.cpp
    src/include/common-sdl.cpp
    src/include/common-ggml.cpp
    src/WhisperStream.cpp
    src/GpioButton.cpp
    src/RespeakerLed.cpp
)

# whisper 라이브러리 찾기
find_library(WHISPER_LIB whisper PATHS /usr/local/lib)
find_library(GGML_LIB ggml PATHS /usr/local/lib)
find_library(GGML_BASE_LIB ggml-base PATHS /usr/local/lib)

if(NOT EXISTS "${SDBUS_LIBRARY}")
    message(FATAL_ERROR "sdbus-c++ library not found: ${SDBUS_LIBRARY}")
endif()

# 링크 라이브러리
target_link_libraries(VoiceInputService
    ${SDL2_LIBRARIES}
    ${GPIOD_LIBRARIES}
    Threads::Threads
    ${SDBUS_LIBRARY}
    ${WHISPER_LIB}
    ${GGML_LIB}
    ${GGML_BASE_LIB}
)

target_compile_options(VoiceInputService PRIVATE ${SDL2_CFLAGS_OTHER} ${GPIOD_CFLAGS_OTHER})
