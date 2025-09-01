cmake_minimum_required(VERSION 3.12)

project(JiviSTT
    VERSION 1.0.0
    DESCRIPTION "Simple Streaming STT using whisper.cpp with VAD"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 컴파일 옵션 설정
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O3")

# 디버그 빌드시 추가 플래그
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -DDEBUG")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -DDEBUG")
endif()

# CMake 모듈 경로 추가
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# 헤더 파일 디렉토리 설정
include_directories(src/include)

# 필수 라이브러리들 찾기
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
find_package(Threads REQUIRED)

# Whisper 라이브러리 찾기
find_package(Whisper)

# OpenMP 찾기 (옵션)
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
endif()

# CUDA 지원 확인 (옵션)
find_package(CUDAToolkit QUIET)
if(CUDAToolkit_FOUND)
    enable_language(CUDA)
    add_definitions(-DGGML_USE_CUDA)
    message(STATUS "CUDA found - GPU acceleration enabled")
else()
    message(STATUS "CUDA not found - CPU only")
endif()

# Metal 지원 (macOS)
if(APPLE)
    find_library(METAL_FRAMEWORK Metal)
    find_library(FOUNDATION_FRAMEWORK Foundation)
    find_library(METALKIT_FRAMEWORK MetalKit)
    if(METAL_FRAMEWORK)
        add_definitions(-DGGML_USE_METAL)
        message(STATUS "Metal found - GPU acceleration enabled")
    endif()
endif()

# 소스 파일들 정의
set(COMMON_SOURCES
    src/include/common.cpp
    src/include/common-sdl.cpp
    src/include/common-ggml.cpp
)

# GGML 소스 파일들 (헤더에서 구현된 것들)
set(GGML_SOURCES
    # GGML 관련 소스들은 대부분 헤더에 구현되어 있거나 별도 라이브러리로 링크됩니다
    # 필요시 추가 소스 파일들을 여기에 추가하세요
)

# Whisper 소스 파일들 (whisper.cpp 라이브러리가 필요)
# whisper.cpp가 별도로 빌드된 라이브러리라고 가정합니다
# 만약 소스 코드가 있다면 여기에 추가하세요

# 메인 실행 파일 생성
add_executable(JiviSTT
    src/JiviSTT.cpp
    ${COMMON_SOURCES}
)

# 링크 라이브러리 설정
target_link_libraries(JiviSTT 
    ${SDL2_LIBRARIES}
    Threads::Threads
    m  # 수학 라이브러리
)

# SDL2 컴파일 플래그 추가
target_compile_options(JiviSTT PRIVATE ${SDL2_CFLAGS_OTHER})

# CUDA 라이브러리 링크 (CUDA가 있는 경우)
if(CUDAToolkit_FOUND)
    target_link_libraries(JiviSTT CUDA::cudart CUDA::cublas)
endif()

# Metal 라이브러리 링크 (macOS)
if(APPLE AND METAL_FRAMEWORK)
    target_link_libraries(JiviSTT 
        ${METAL_FRAMEWORK} 
        ${FOUNDATION_FRAMEWORK} 
        ${METALKIT_FRAMEWORK}
    )
endif()

# Whisper 라이브러리 링크
if(WHISPER_FOUND)
    target_link_libraries(JiviSTT whisper::whisper)
    
    # GGML 기본 라이브러리도 링크 (필요한 경우)
    find_library(GGML_BASE_LIB ggml-base PATHS /usr/local/lib /usr/lib)
    if(GGML_BASE_LIB)
        target_link_libraries(JiviSTT ${GGML_BASE_LIB})
        message(STATUS "GGML Base 라이브러리가 링크되었습니다: ${GGML_BASE_LIB}")
    endif()
    
    message(STATUS "Whisper 라이브러리가 링크되었습니다")
else()
    # whisper.cpp가 하위 디렉토리에 있는 경우 시도
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/whisper.cpp/CMakeLists.txt")
        message(STATUS "whisper.cpp 하위 디렉토리를 추가합니다")
        add_subdirectory(whisper.cpp)
        target_link_libraries(JiviSTT whisper)
    else()
        message(WARNING "whisper.cpp 라이브러리를 찾을 수 없습니다. 다음 중 하나를 수행하세요:")
        message(WARNING "1. whisper.cpp 저장소 클론: git clone https://github.com/ggerganov/whisper.cpp.git")
        message(WARNING "2. whisper.cpp를 시스템에 설치")
        message(WARNING "3. 미리 빌드된 라이브러리를 cmake/FindWhisper.cmake에서 지정한 경로에 복사")
    endif()
endif()

# 설치 설정
install(TARGETS JiviSTT
    RUNTIME DESTINATION bin
)

# models 디렉토리가 있다면 함께 설치
if(EXISTS ${CMAKE_SOURCE_DIR}/models)
    install(DIRECTORY models/
        DESTINATION share/JiviSTT/models
    )
endif()

# 빌드 정보 출력
message(STATUS "=== JiviSTT Build Configuration ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "SDL2 found: ${SDL2_FOUND}")
message(STATUS "OpenMP found: ${OpenMP_CXX_FOUND}")
message(STATUS "CUDA found: ${CUDAToolkit_FOUND}")
if(APPLE)
    message(STATUS "Metal found: ${METAL_FRAMEWORK}")
endif()
message(STATUS "=====================================")
