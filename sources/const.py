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
SEC_BETWEEN_ACTIVATION_AND_SAVING_CLIP = 1
SEC_BETWEEN_TWO_ACTIVATIONS = 4
WAKEUP_THRESHOLD = 0.5
DISABLE_ACTIVATION_SOUND = False

# VAD Detection Custom 상수
VAD_CONFIDENCE_THRESHOLD = 0.5
VAD_MIN_RECORD_TIME = 10
OUTPUT_DIR = './audios/output/vad'
