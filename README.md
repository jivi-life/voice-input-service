# JIBI STT
## Useful commands
- venv 가상환경 생성
`python3 -m venv .venv`

- 가상환경 진입
`source .venv/bin/activate`

- 의존성 패키지 정보 업데이트
`pip freeze > packages.txt`

- 의존성 패키지 설치
`pip install -r packages.txt`

## Features
- [OpenWakeWord](https://github.com/dscripka/openWakeWord/tree/main) 를 활용한 WakeWord Detection (Apache 2.0 License)
- [Silero VAD](https://github.com/snakers4/silero-vad) 를 활용한 Voice Activity Detection (MIT License)
- [Faster Whisper](https://github.com/guoyww/faster-whisper) 를 활용한 Speech Recognition (MIT License)



## References
- [Wakeword 모델 학습에 대한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/notebooks/training_models.ipynb)
- [학습데이터 벌크 생성을 위한 상세 가이드](https://github.com/dscripka/openWakeWord/blob/main/docs/synthetic_data_generation.md)
- [Home Assistant Wakewords Collection](https://github.com/fwartner/home-assistant-wakewords-collection?tab=readme-ov-file)
  - 사전 학습된 wakeword 모델이 여럿 정리되어 있음