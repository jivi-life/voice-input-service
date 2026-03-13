# VoiceInputService

Whisper 기반 VoiceInputService
- 임시로 GPIO 버튼으로 시작, 종료

## 특징

- Whisper 모델 기반 STT
- GPIO 버튼으로 녹음 시작/취소
- VAD 를 통해 녹음 종료를 인지 (미구현) -> 임시 하드코딩으로 5초 녹음 후 종료하도록 구현

## 요구사항

- CMake 3.12+
- SDL2
- libgpiod
- whisper.cpp (libwhisper, libggml, libggml-base)
- C++17

## 빌드

```bash
# 의존성 설치 (Ubuntu/Debian)
sudo apt-get install cmake libsdl2-dev libgpiod-dev

# whisper.cpp 설치 (별도로 빌드 필요)
# https://github.com/ggerganov/whisper.cpp

# 프로젝트 빌드
./build.sh

# 또는 clean 빌드
./build.sh clean
```

## 실행

```bash
./build/VoiceInputService
```

**버튼 동작:**
- 짧게 누름: VoiceInput 시작/취소
- 길게 누름 (1초): 프로그램 종료

## 프로젝트 구조

```
src/
├── WhisperStream.*    # Whisper STT 코어 (녹음 → STT)
├── VoiceInputService.*          # 메인 로직 (GPIO + STT 통합)
├── GpioButton.*       # GPIO 버튼 제어
└── main.cpp           # 진입점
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
