cmake_minimum_required(VERSION 3.12)
project(JiviSTT LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O3 -Wno-format-truncation")

# 헤더 파일 경로 설정
include_directories(src/include)
include_directories(/usr/include/SDL2)
include_directories(/usr/local/include)
include_directories(/opt/jivi/include)

# 라이브러리 찾기
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(GPIOD REQUIRED libgpiod)
find_package(Threads REQUIRED)
find_package(sdbus-c++ REQUIRED)

# 실행 파일 생성
add_executable(JiviSTT
    src/main.cpp
    src/JiviSTT.cpp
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

# 링크 라이브러리
target_link_libraries(JiviSTT
    ${SDL2_LIBRARIES}
    ${GPIOD_LIBRARIES}
    Threads::Threads
    SDBusCpp::sdbus-c++
    ${WHISPER_LIB}
    ${GGML_LIB}
    ${GGML_BASE_LIB}
)

target_compile_options(JiviSTT PRIVATE ${SDL2_CFLAGS_OTHER} ${GPIOD_CFLAGS_OTHER})
