#!/bin/bash

# VoiceInputService 빌드 스크립트
#
# 사용법: ./scripts/build.sh [옵션]
# 옵션:
#   clean    - 빌드 디렉토리 정리 후 빌드
#   debug    - 디버그 모드로 빌드
#   release  - 릴리스 모드로 빌드 (기본값)

set -e

# 색상 정의
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 스크립트 디렉토리 기준으로 프로젝트 루트 찾기
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

print_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 기본 설정
BUILD_TYPE="Release"
BUILD_DIR="build"

# 인수 처리
while [[ $# -gt 0 ]]; do
    case $1 in
        clean)
            print_info "빌드 디렉토리 정리 중..."
            rm -rf "$PROJECT_ROOT/$BUILD_DIR"
            shift
            ;;
        debug)
            BUILD_TYPE="Debug"
            print_info "디버그 모드로 빌드합니다"
            shift
            ;;
        release)
            BUILD_TYPE="Release"
            print_info "릴리스 모드로 빌드합니다"
            shift
            ;;
        -h|--help)
            echo "VoiceInputService 빌드 스크립트"
            echo ""
            echo "사용법: $0 [옵션]"
            echo ""
            echo "옵션:"
            echo "  clean    빌드 디렉토리 정리 후 빌드"
            echo "  debug    디버그 모드로 빌드"
            echo "  release  릴리스 모드로 빌드 (기본값)"
            echo "  -h, --help  이 도움말 출력"
            echo ""
            echo "예시:"
            echo "  $0                # 릴리스 빌드"
            echo "  $0 clean debug    # 정리 후 디버그 빌드"
            exit 0
            ;;
        *)
            print_error "알 수 없는 옵션: $1"
            exit 1
            ;;
    esac
done

# 프로젝트 루트로 이동
cd "$PROJECT_ROOT"

# 필수 의존성 확인
print_info "의존성 확인 중..."

if ! pkg-config --exists sdl2 2>/dev/null; then
    print_error "SDL2가 설치되지 않았습니다. ./scripts/setup.sh 를 먼저 실행하세요."
    exit 1
fi

if ! pkg-config --exists libgpiod 2>/dev/null; then
    print_error "libgpiod가 설치되지 않았습니다. ./scripts/setup.sh 를 먼저 실행하세요."
    exit 1
fi

if ! command -v cmake &>/dev/null; then
    print_error "CMake가 설치되지 않았습니다. ./scripts/setup.sh 를 먼저 실행하세요."
    exit 1
fi

WHISPER_LIB=$(find /usr/local/lib /usr/local/lib64 -maxdepth 1 -name "libwhisper.*" 2>/dev/null | head -1)
if [ -z "$WHISPER_LIB" ]; then
    print_error "whisper.cpp 라이브러리가 설치되지 않았습니다. ./scripts/setup.sh 를 먼저 실행하세요."
    exit 1
fi

print_info "의존성 확인 완료"

# 빌드 디렉토리 생성 및 CMake 설정
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

print_info "CMake 설정 중... (빌드 타입: $BUILD_TYPE)"

cmake .. \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

print_info "빌드 중..."

NPROC=$(nproc 2>/dev/null || echo 4)
make -j"$NPROC"

print_info "빌드 완료!"
print_info "실행 파일: $BUILD_DIR/VoiceInputService"

# 실행 방법 안내
echo ""
print_info "실행: ./scripts/run.sh 또는 ./$BUILD_DIR/VoiceInputService"

if [ ! -d "$PROJECT_ROOT/models" ] || [ -z "$(ls -A "$PROJECT_ROOT/models" 2>/dev/null)" ]; then
    echo ""
    print_warning "models 디렉토리가 비어있습니다. ./scripts/setup.sh --model base 실행"
fi
