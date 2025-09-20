# JIVI STT
- 목적: 사용자 발화(호출)를 텍스트로 변환
- 입력: 사용자 호출과 음성
- 출력: 사용자 음성 Text

# JIVI VAD-STT-CMDProc

## 개발환경 설정

### python 3.11 설치

1. 파이썬 3.11로 환경 생성 권장 (ctranslate2, torchaudio 호환성 문제 있음)

### 의존성 패키지 설치

1. (최초 1회) venv 가상환경 생성

`python3.11 -m venv .venv`

2. 가상환경 진입
   `source .venv/bin/activate`

3. 가상환경 확인
   `which pip`

4. pip 버전 업데이트
   `pip install --upgrade pip`

5. 의존성 패키지 설치
   `pip install -r requirements.txt`

### 의존성 패키지 업데이트 (option)

1. 필요한 패키지 설치

2. 의존성 패키지 정보 업데이트
   `pip freeze > requirements.txt`

### 로컬 테스트

1. venv 가상환경 루트에서(jivi-stt) 실행
   `python3 sources/main.py`
2. 음성으로 "지비야" 호출 후 "콘센트 꺼줘/켜줘/이름 설정" 명령

## 사용 라이브러리

- [OpenWakeWord](https://github.com/dscripka/openWakeWord/tree/main) 를 활용한 WakeWord Detection (Apache 2.0 License)
- [Silero VAD](https://github.com/snakers4/silero-vad) 를 활용한 Voice Activity Detection (MIT License) - OpenWakeWord 내장함수 사용
- [Faster Whisper](https://github.com/guoyww/faster-whisper) 를 활용한 STT (MIT License)

## 참고자료

- [Wakeword 모델 학습에 대한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/notebooks/training_models.ipynb)
- [학습데이터 벌크 생성을 위한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/docs/synthetic_data_generation.md)
- [Home Assistant Wakewords Collection](https://github.com/fwartner/home-assistant-wakewords-collection?tab=readme-ov-file)
  - 사전 학습된 wakeword 모델이 여럿 정리되어 있음
- [Confluence-음성인식](https://jibi.atlassian.net/wiki/spaces/Jibi/pages/38961180)

# JIBI STT Configuration Guide

이 문서는 JIBI STT 시스템의 설정 파일 구조와 목적을 설명합니다.

## 설정 파일 구조

### 1. actions_config.json

음성 명령어의 동작을 정의하는 설정 파일입니다.

```json
{
  "on": { "synonyms": ["켜", "켜줘", ...] },
  "off": { "synonyms": ["꺼", "꺼줘", ...] },
  "up": { "synonyms": ["올려", "올려줘", ...] },
  "down": { "synonyms": ["내려", "내려줘", ...] },
  "open": { "synonyms": ["열어", "열어줘", ...] },
  "close": { "synonyms": ["닫아", "닫아줘", ...] }
}
```

### 2. installed_tools_config.json

설치된 도구들의 위치와 ID 정보를 관리하는 설정 파일입니다.

```json
{
  "installed_tools": [
    {
      "tool_name": "monitor",
      "location": "안방",
      "device_id": "monitor_1"
    }
    // ... 기타 설치된 도구들
  ]
}
```

### 3. locations_config.json

시스템에서 인식하는 위치 정보를 정의하는 설정 파일입니다.

```json
{
  "locations": [
    {
      "name": "안방",
      "synonyms": ["안방", "침실", "방안"],
      "description": "침실 공간"
    }
    // ... 기타 위치 정보
  ]
}
```

### 4. tools_config.json

제어 가능한 도구들의 기능과 동작을 정의하는 설정 파일입니다.

```json
[
  {
    "name": "monitor",
    "synonyms": ["모니터", "화면", "디스플레이"],
    "actions": {
      "on": "turn_on_monitor",
      "off": "turn_off_monitor"
    },
    "description": "방안에 있는 모니터를 제어합니다."
  }
  // ... 기타 도구 정보
]
```

## 지원하는 도구 종류

1. **모니터 (Monitor)**

   - 위치: 안방, 거실
   - 동작: 켜기, 끄기

2. **조명 (Light)**

   - 위치: 안방, 거실, 주방, 화장실, 현관
   - 동작: 켜기, 끄기

3. **커튼 (Curtain)**

   - 동작: 열기, 닫기

4. **에어컨 (Air Conditioner)**
   - 위치: 거실
   - 동작: 켜기, 끄기, 온도 올리기, 온도 내리기

## 지원하는 위치

- 안방 (침실)
- 거실 (응접실)
- 주방 (부엌)
- 화장실
- 현관
- 베란다
