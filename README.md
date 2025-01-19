# JIBI STT
## 개발환경 설정
### python 3.11 설치
### 의존성 패키지 설치
1. 라이브러리 설치
`brew install portaudio`
`brew install pkgconfig`

2. (최초 1회) venv 가상환경 생성
# 파이썬 3.11로 환경 생성 권장 (ctranslate2, torchaudio 호환성 문제 있음)
`python3.11 -m venv .venv`

3. 가상환경 진입
`source .venv/bin/activate`

4. 가상환경 확인
`which pip`

5. pip 버전 업데이트
`pip install --upgrade pip`

6. 의존성 패키지 설치
`pip install -r packages.txt`

### 의존성 패키지 업데이트
1. 필요한 패키지 설치

2. 의존성 패키지 정보 업데이트
`pip freeze > packages.txt`

### 로컬 테스트
1. venv 가상환경 루트에서(jibi-stt) 실행
`python3 sources/main.py`

## 사용 라이브러리
- [OpenWakeWord](https://github.com/dscripka/openWakeWord/tree/main) 를 활용한 WakeWord Detection (Apache 2.0 License)
- [Silero VAD](https://github.com/snakers4/silero-vad) 를 활용한 Voice Activity Detection (MIT License)
- [Faster Whisper](https://github.com/guoyww/faster-whisper) 를 활용한 Speech Recognition (MIT License)

## 참고자료
- [Wakeword 모델 학습에 대한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/notebooks/training_models.ipynb)
- [학습데이터 벌크 생성을 위한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/docs/synthetic_data_generation.md)
- [Home Assistant Wakewords Collection](https://github.com/fwartner/home-assistant-wakewords-collection?tab=readme-ov-file)
  - 사전 학습된 wakeword 모델이 여럿 정리되어 있음