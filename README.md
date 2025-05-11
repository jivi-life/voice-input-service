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