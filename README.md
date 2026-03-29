# VoiceInputService

Whisper 기반 VoiceInputService
- 임시로 GPIO 버튼으로 시작, 종료

## 특징

- Whisper 모델 기반 STT
- GPIO 버튼으로 녹음 시작/취소
- VAD 를 통해 녹음 종료를 인지 (미구현) -> 임시 하드코딩으로 5초 녹음 후 종료하도록 구현

## 요구사항

- CMake 3.12+
- build-essential (gcc, g++, make)
- SDL2
- libgpiod
- whisper.cpp (libwhisper, libggml, libggml-base)
- C++17

## 환경 설정

```bash
# 시스템 의존성 + whisper.cpp 서브모듈 빌드/설치
./scripts/setup.sh

# 옵션: Whisper 모델도 함께 다운로드
./scripts/setup.sh --model base
```

## 빌드

```bash
# 프로젝트 빌드 (릴리스 모드)
./scripts/build.sh

# clean 빌드
./scripts/build.sh clean

# 디버그 모드 빌드
./scripts/build.sh debug

# clean 후 디버그 빌드
./scripts/build.sh clean debug
```

## 실행

```bash
# 스크립트로 실행
./scripts/run.sh

# 또는 직접 실행
./build/VoiceInputService
```

**버튼 동작:**
- 짧게 누름: VoiceInput 시작/취소
- 길게 누름 (1초): 프로그램 종료

## 프로젝트 구조

```
├── scripts/
│   ├── setup.sh           # 환경 설정 (의존성 설치, whisper.cpp 빌드)
│   ├── build.sh           # 빌드 스크립트
│   └── run.sh             # 실행 스크립트
├── src/
│   ├── include/           # whisper.cpp common 헬퍼
│   ├── dbus/
│   │   └── STTAdaptor.h   # DBus 인터페이스
│   ├── WhisperStream.*    # Whisper STT 코어 (녹음 → STT)
│   ├── VoiceInputService.*  # 메인 로직 (GPIO + STT 통합)
│   ├── GpioButton.*       # GPIO 버튼 제어
│   ├── RespeakerLed.*     # ReSpeaker LED 제어
│   └── main.cpp           # 진입점
└── models/                # Whisper 모델 파일 (.bin)
```

## 주요 API

### WhisperStream
```cpp
// 동기 방식: 녹음 → STT 수행 (blocking)
std::string recordAndTranscribe();

// 녹음 중지/취소
void stopRecording();   // 정상 종료 (VoiceInputService 수행)
void cancelRecording(); // 취소 (VoiceInputService 스킵)
```

## 라이센스

MIT
