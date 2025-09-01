# FindWhisper.cmake
# whisper.cpp 라이브러리를 찾는 CMake 모듈

# whisper.cpp 라이브러리와 헤더 파일 경로를 찾습니다
# 다음 변수들을 설정합니다:
#  WHISPER_FOUND - whisper 라이브러리가 발견되었는지 여부
#  WHISPER_INCLUDE_DIRS - whisper 헤더 파일 디렉토리
#  WHISPER_LIBRARIES - whisper 라이브러리 파일들
#  WHISPER_DEFINITIONS - 컴파일 정의

# 헤더 파일 찾기
find_path(WHISPER_INCLUDE_DIR
    NAMES whisper.h
    PATHS
        ${CMAKE_CURRENT_SOURCE_DIR}/whisper.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/include
        /usr/local/include
        /usr/include
        /opt/homebrew/include  # macOS Homebrew
    PATH_SUFFIXES whisper
)

# 라이브러리 찾기
find_library(WHISPER_LIBRARY
    NAMES whisper libwhisper
    PATHS
        ${CMAKE_CURRENT_SOURCE_DIR}/whisper.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}
        /usr/local/lib
        /usr/lib
        /opt/homebrew/lib  # macOS Homebrew
    PATH_SUFFIXES lib
)

# GGML 라이브러리도 함께 찾기 (whisper.cpp에 포함된 경우)
find_library(GGML_LIBRARY
    NAMES ggml libggml
    PATHS
        ${CMAKE_CURRENT_SOURCE_DIR}/whisper.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}
        /usr/local/lib
        /usr/lib
        /opt/homebrew/lib
    PATH_SUFFIXES lib
)

# 결과 처리
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Whisper
    REQUIRED_VARS WHISPER_LIBRARY WHISPER_INCLUDE_DIR
)

if(WHISPER_FOUND)
    set(WHISPER_LIBRARIES ${WHISPER_LIBRARY})
    set(WHISPER_INCLUDE_DIRS ${WHISPER_INCLUDE_DIR})
    
    # GGML 라이브러리가 별도로 있다면 추가
    if(GGML_LIBRARY)
        list(APPEND WHISPER_LIBRARIES ${GGML_LIBRARY})
    endif()
    
    # whisper 타겟 생성 (이미 존재하지 않는 경우)
    if(NOT TARGET whisper::whisper)
        add_library(whisper::whisper UNKNOWN IMPORTED)
        set_target_properties(whisper::whisper PROPERTIES
            IMPORTED_LOCATION "${WHISPER_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${WHISPER_INCLUDE_DIR}"
        )
        
        # GGML이 별도 라이브러리인 경우 의존성 추가
        if(GGML_LIBRARY)
            add_library(whisper::ggml UNKNOWN IMPORTED)
            set_target_properties(whisper::ggml PROPERTIES
                IMPORTED_LOCATION "${GGML_LIBRARY}"
            )
            set_target_properties(whisper::whisper PROPERTIES
                INTERFACE_LINK_LIBRARIES whisper::ggml
            )
        endif()
    endif()
    
    message(STATUS "Found Whisper: ${WHISPER_LIBRARY}")
    message(STATUS "Whisper include dir: ${WHISPER_INCLUDE_DIR}")
    if(GGML_LIBRARY)
        message(STATUS "Found GGML: ${GGML_LIBRARY}")
    endif()
else()
    message(STATUS "Whisper not found")
endif()

# 변수 마킹
mark_as_advanced(
    WHISPER_INCLUDE_DIR
    WHISPER_LIBRARY
    GGML_LIBRARY
)
