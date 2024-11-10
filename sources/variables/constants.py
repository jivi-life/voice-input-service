import platform
if platform.system() == "Windows":
    import pyaudiowpatch as pyaudio
else:
    import pyaudio

# OpenWakeWord 관련 상수
OPENWAKEWORD_VAD_THRESHOLD = 0.0
OPENWAKEWORD_NOISE_SUPPRESSION = False # 노이즈 제거 기능 사용 시 오류 발생
OPENWAKEWORD_CHUNK_SIZE = 1600
OPENWAKEWORD_INFERENCE_FRAMEWORK = 'onnx'

# Microphone stream 관련 상수
MIC_FORMAT = pyaudio.paInt16
MIC_CHANNELS = 1
MIC_RATE = 16000
MIC_CHUNK = OPENWAKEWORD_CHUNK_SIZE

# 녹음 관련 상수
RECORD_FORMAT = pyaudio.paInt16
RECORD_CHANNELS = 1
RECORD_RATE = 16000
RECORD_CHUNK = int(RECORD_RATE / 10)
RECORD_NUM_SAMPLES = 512

# Wakeword Detection Custom 상수
SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION = 2
WAKEUP_THRESHOLD = 0.5
DISABLE_ACTIVATION_SOUND = False

# VAD Detection Custom 상수
VAD_CONFIDENCE_THRESHOLD = 0.5
SEC_FOR_MIN_RECORD_TIME = 2         # 최소 녹음 시간
SEC_FOR_RECORD_END_COUNTDOWN = 1    # VAD 되지 않는 경우 녹음 종료까지 대기 시간. 대기 중 VAD 시 초기화 됨.
VAD_OUTPUT_DIR = './audios/output/vad'

# STT Converter Custom 상수
STT_MODEL_SIZE = "medium"
STT_OUTPUT_DIR = './audios/output/stt'