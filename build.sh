#!/bin/bash

# JiviSTT 빌드 스크립트
# 
# 사용법: ./build.sh [옵션]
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

# 함수 정의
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
            rm -rf "$BUILD_DIR"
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
            echo "JiviSTT 빌드 스크립트"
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

# 필수 의존성 확인
print_info "의존성 확인 중..."

# SDL2 확인
if ! pkg-config --exists sdl2; then
    print_error "SDL2가 설치되지 않았습니다. 다음 명령으로 설치하세요:"
    echo "  Ubuntu/Debian: sudo apt-get install libsdl2-dev"
    echo "  CentOS/RHEL: sudo yum install SDL2-devel"
    echo "  Arch: sudo pacman -S sdl2"
    exit 1
fi

# CMake 확인
if ! command -v cmake &> /dev/null; then
    print_error "CMake가 설치되지 않았습니다. 다음 명령으로 설치하세요:"
    echo "  Ubuntu/Debian: sudo apt-get install cmake"
    echo "  CentOS/RHEL: sudo yum install cmake"
    echo "  Arch: sudo pacman -S cmake"
    exit 1
fi

print_info "의존성 확인 완료"

# whisper.cpp 라이브러리 경고
if [ ! -f "libwhisper.a" ] && [ ! -f "libwhisper.so" ] && [ ! -d "whisper.cpp" ]; then
    print_warning "whisper.cpp 라이브러리를 찾을 수 없습니다."
    print_warning "다음 중 하나를 수행하세요:"
    print_warning "1. whisper.cpp 저장소를 클론하고 빌드: git clone https://github.com/ggerganov/whisper.cpp.git"
    print_warning "2. 미리 빌드된 라이브러리를 프로젝트 루트에 복사"
    print_warning "3. CMakeLists.txt에서 whisper 라이브러리 경로를 수정"
fi

# 빌드 디렉토리 생성
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

print_info "CMake 설정 중... (빌드 타입: $BUILD_TYPE)"

# CMake 설정
cmake .. \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

print_info "빌드 중..."

# 병렬 빌드 (CPU 코어 수만큼)
NPROC=$(nproc 2>/dev/null || echo 4)
make -j"$NPROC"

print_info "빌드 완료!"
print_info "실행 파일: $BUILD_DIR/JiviSTT"

# 실행 방법 안내
echo ""
print_info "실행 방법:"
echo "  cd $BUILD_DIR"
echo "  ./JiviSTT --help        # 도움말 보기"
echo "  ./JiviSTT               # 기본 설정으로 실행"
echo "  ./JiviSTT -m ../models/ggml-base.bin  # 특정 모델로 실행"

# models 디렉토리 확인
if [ ! -d "../models" ] || [ -z "$(ls -A ../models 2>/dev/null)" ]; then
    echo ""
    print_warning "models 디렉토리가 비어있거나 존재하지 않습니다."
    print_warning "whisper.cpp에서 모델을 다운로드하세요:"
    print_warning "  bash ../download-ggml-model.sh base"
fi
