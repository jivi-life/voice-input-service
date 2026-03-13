#!/bin/bash

# VoiceInputService 환경 설정 스크립트
#
# 의존성 설치 및 whisper.cpp 서브모듈 초기화/빌드/설치를 수행합니다.
#
# 사용법: ./scripts/setup.sh [옵션]
# 옵션:
#   --no-system-deps   시스템 패키지 설치 건너뛰기
#   --no-whisper       whisper.cpp 빌드/설치 건너뛰기
#   --model MODEL      Whisper 모델 다운로드 (예: base, base.en)
#   -h, --help         도움말 출력

set -e

# 색상 정의
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 스크립트 디렉토리 기준으로 프로젝트 루트 찾기
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
WHISPER_DIR="$PROJECT_ROOT/third_party/whisper.cpp"

print_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 기본 옵션
INSTALL_SYSTEM_DEPS=true
INSTALL_WHISPER=true
DOWNLOAD_MODEL=""

# 인수 처리
while [[ $# -gt 0 ]]; do
    case $1 in
        --no-system-deps)
            INSTALL_SYSTEM_DEPS=false
            shift
            ;;
        --no-whisper)
            INSTALL_WHISPER=false
            shift
            ;;
        --model)
            DOWNLOAD_MODEL="${2:-base}"
            shift 2
            ;;
        -h|--help)
            echo "VoiceInputService 환경 설정 스크립트"
            echo ""
            echo "사용법: $0 [옵션]"
            echo ""
            echo "옵션:"
            echo "  --no-system-deps   시스템 패키지 설치 건너뛰기"
            echo "  --no-whisper       whisper.cpp 빌드/설치 건너뛰기"
            echo "  --model MODEL      Whisper 모델 다운로드 (기본: base)"
            echo "                     예: base, base.en, tiny, small"
            echo "  -h, --help         이 도움말 출력"
            echo ""
            echo "예시:"
            echo "  $0                      # 전체 설정"
            echo "  $0 --model base.en      # base.en 모델 포함 설정"
            echo "  $0 --no-system-deps     # 시스템 패키지 제외"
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
print_info "프로젝트 루트: $PROJECT_ROOT"

# 1. 시스템 의존성 설치
if [ "$INSTALL_SYSTEM_DEPS" = true ]; then
    print_info "시스템 의존성 설치 중..."

    if [ -f /etc/debian_version ] || [ -f /etc/os-release ] && grep -qE 'ID=(debian|ubuntu|raspbian)' /etc/os-release 2>/dev/null; then
        print_info "apt 패키지 매니저 사용 (Debian/Ubuntu/Raspberry Pi OS)"
        sudo apt-get update
        sudo apt-get install -y \
            cmake \
            build-essential \
            libsdl2-dev \
            libgpiod-dev \
            git
        # Raspberry Pi에서 SPI 활성화
        if command -v raspi-config &>/dev/null; then
            print_info "Raspberry Pi SPI 활성화 중..."
            sudo raspi-config nonint do_spi 0
        fi
        print_info "시스템 의존성 설치 완료"
    else
        print_warning "Debian/Ubuntu 계열이 아닙니다. 다음 패키지를 수동으로 설치하세요:"
        echo "  - cmake (3.12+)"
        echo "  - build-essential (gcc, g++, make)"
        echo "  - libsdl2-dev"
        echo "  - libgpiod-dev"
        echo "  - git"
        echo ""
        echo "  Ubuntu/Debian: sudo apt-get install cmake build-essential libsdl2-dev libgpiod-dev git"
        echo "  CentOS/RHEL: sudo yum install cmake gcc-c++ make SDL2-devel libgpiod-devel git"
        echo "  Arch: sudo pacman -S cmake base-devel sdl2 libgpiod git"
    fi
fi

# 2. whisper.cpp 서브모듈 초기화 및 빌드/설치
if [ "$INSTALL_WHISPER" = true ]; then
    print_info "whisper.cpp 서브모듈 초기화 중..."
    git submodule update --init --recursive third_party/whisper.cpp

    if [ ! -d "$WHISPER_DIR" ]; then
        print_error "whisper.cpp 서브모듈을 찾을 수 없습니다: $WHISPER_DIR"
        exit 1
    fi

    print_info "whisper.cpp 빌드 중..."
    cd "$WHISPER_DIR"
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    NPROC=$(nproc 2>/dev/null || echo 4)
    cmake --build build -j"$NPROC"

    print_info "whisper.cpp 설치 중 ( /usr/local )..."
    sudo cmake --install build
    sudo ldconfig

    cd "$PROJECT_ROOT"
    print_info "whisper.cpp 설치 완료"
fi

# 3. Whisper 모델 다운로드 (선택)
if [ -n "$DOWNLOAD_MODEL" ]; then
    if [ ! -d "$WHISPER_DIR" ]; then
        print_info "모델 다운로드를 위해 whisper.cpp 서브모듈 초기화 중..."
        git submodule update --init --recursive third_party/whisper.cpp
    fi
    if [ ! -d "$WHISPER_DIR" ]; then
        print_warning "whisper.cpp가 없어 모델 다운로드를 건너뜁니다."
    else
        print_info "Whisper 모델 다운로드 중: $DOWNLOAD_MODEL"
        mkdir -p "$PROJECT_ROOT/models"
        bash "$WHISPER_DIR/models/download-ggml-model.sh" "$DOWNLOAD_MODEL" "$PROJECT_ROOT/models"
        print_info "모델 저장 경로: $PROJECT_ROOT/models/ggml-$DOWNLOAD_MODEL.bin"
    fi
fi

print_info "설정 완료!"
echo ""
echo "다음 단계:"
echo "  1. 빌드: ./scripts/build.sh"
echo "  2. 실행: ./scripts/run.sh (또는 ./build/VoiceInputService)"
if [ -z "$DOWNLOAD_MODEL" ]; then
    echo ""
    print_warning "Whisper 모델이 없으면 --model 옵션으로 다운로드하세요:"
    echo "  $0 --model base      # 또는 base.en, tiny, small 등"
fi
