# JiviSTT 빌드 가이드

JiviSTT는 whisper.cpp를 기반으로 한 실시간 음성 인식 시스템입니다.

## 필수 의존성

### 시스템 의존성
- **CMake** (3.12 이상)
- **C++17** 호환 컴파일러 (GCC 7+ 또는 Clang 5+)
- **SDL2** 개발 라이브러리
- **pkg-config**

### 의존성 설치

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install cmake build-essential libsdl2-dev pkg-config
```

#### CentOS/RHEL/Fedora
```bash
# CentOS/RHEL
sudo yum install cmake gcc-c++ SDL2-devel pkgconfig

# Fedora
sudo dnf install cmake gcc-c++ SDL2-devel pkgconfig
```

#### macOS
```bash
# Homebrew 사용
brew install cmake sdl2 pkg-config

# MacPorts 사용
sudo port install cmake libsdl2 pkgconfig
```

#### Arch Linux
```bash
sudo pacman -S cmake gcc sdl2 pkg-config
```

## whisper.cpp 설정

JiviSTT를 빌드하기 전에 whisper.cpp 라이브러리가 필요합니다. 다음 중 하나의 방법을 선택하세요:

### 방법 1: whisper.cpp 하위 디렉토리로 추가 (권장)

```bash
cd /home/khm/source/jibi-stt
git clone https://github.com/ggerganov/whisper.cpp.git
```

### 방법 2: whisper.cpp 시스템 전체 설치

```bash
# 별도 디렉토리에서 whisper.cpp 빌드
git clone https://github.com/ggerganov/whisper.cpp.git
cd whisper.cpp
mkdir build && cd build
cmake ..
make -j$(nproc)
sudo make install
```

### 방법 3: 미리 빌드된 라이브러리 사용

미리 빌드된 `libwhisper.a` 또는 `libwhisper.so` 파일이 있다면:
- 라이브러리 파일을 프로젝트 루트 또는 `/usr/local/lib`에 복사
- 헤더 파일들을 `src/include` 또는 `/usr/local/include`에 복사

## 빌드 방법

### 자동 빌드 스크립트 사용 (권장)

```bash
cd /home/khm/source/jibi-stt

# 기본 릴리스 빌드
./build.sh

# 정리 후 디버그 빌드
./build.sh clean debug

# 도움말 보기
./build.sh --help
```

### 수동 빌드

```bash
cd /home/khm/source/jibi-stt

# 빌드 디렉토리 생성
mkdir build && cd build

# CMake 설정
cmake .. -DCMAKE_BUILD_TYPE=Release

# 빌드 (병렬 처리)
make -j$(nproc)
```

## 모델 다운로드

음성 인식을 위해 Whisper 모델이 필요합니다:

```bash
# whisper.cpp 디렉토리에서 (방법 1을 사용한 경우)
cd whisper.cpp
bash ./models/download-ggml-model.sh base

# 또는 직접 models 디렉토리 생성
mkdir -p models
cd models
wget https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base.bin
```

### 사용 가능한 모델들
- `tiny`: 39MB, 빠름, 정확도 낮음
- `base`: 142MB, 균형잡힌 성능 (권장)
- `small`: 466MB, 좋은 정확도
- `medium`: 1.5GB, 높은 정확도
- `large`: 2.9GB, 최고 정확도

## 실행

```bash
cd build

# 기본 설정으로 실행 (한국어)
./JiviSTT

# 영어 모델로 실행
./JiviSTT -l en -m ../models/ggml-base.en.bin

# GPU 없이 실행
./JiviSTT --no-gpu

# 도움말 보기
./JiviSTT --help
```

## 빌드 옵션

CMake 설정 시 다음 옵션들을 사용할 수 있습니다:

```bash
# GPU 가속 비활성화
cmake .. -DCMAKE_BUILD_TYPE=Release -DGGML_CUDA=OFF

# OpenMP 비활성화
cmake .. -DCMAKE_BUILD_TYPE=Release -DGGML_OPENMP=OFF

# 디버그 정보 포함
cmake .. -DCMAKE_BUILD_TYPE=Debug
```

## 문제 해결

### SDL2 관련 오류
```
Could NOT find PkgConfig (missing: PKG_CONFIG_EXECUTABLE)
```
**해결책**: pkg-config 설치
```bash
sudo apt-get install pkg-config  # Ubuntu/Debian
```

### whisper.cpp 관련 오류
```
whisper.cpp 라이브러리를 찾을 수 없습니다
```
**해결책**: 위의 "whisper.cpp 설정" 섹션을 참조하여 라이브러리를 설정하세요.

### 컴파일 오류
```
error: 'class' does not name a type
```
**해결책**: C++17 호환 컴파일러를 사용하고 있는지 확인하세요.

### 런타임 오류
```
오류: 오디오 초기화 실패
```
**해결책**: 
1. 마이크가 연결되어 있는지 확인
2. 오디오 권한이 있는지 확인
3. 다른 프로그램이 마이크를 사용하고 있지 않은지 확인

## 성능 최적화

### CPU 최적화
- OpenMP 활성화 (기본값)
- 적절한 스레드 수 설정: `./JiviSTT -t 4`

### GPU 가속
- **NVIDIA GPU**: CUDA 설치 후 빌드
- **AMD GPU**: ROCm 설치 후 빌드
- **Apple Silicon**: Metal 자동 활성화

### 메모리 사용량 줄이기
- 작은 모델 사용 (`tiny` 또는 `base`)
- 오디오 버퍼 크기 줄이기

## 디렉토리 구조

```
jibi-stt/
├── src/
│   ├── JiviSTT.cpp          # 메인 소스 파일
│   └── include/             # 헤더 파일들
│       ├── common.h
│       ├── common-sdl.h
│       ├── common-whisper.h
│       └── whisper.h
├── models/                  # Whisper 모델 파일들
├── whisper.cpp/            # whisper.cpp 서브모듈 (선택)
├── cmake/                  # CMake 모듈들
│   └── FindWhisper.cmake
├── CMakeLists.txt          # CMake 설정
├── build.sh               # 빌드 스크립트
└── BUILD.md               # 이 파일
```
