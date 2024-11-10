import platform
from variables import constants
if platform.system() == "Windows":
    import pyaudiowpatch as pyaudio
else:
    import pyaudio
import numpy as np
from openwakeword.model import Model
from openwakeword.utils import download_models
import time
from utils.beep import playBeep
from voice_recorder import VoiceRecorder
from stt_converter import STTConverter
from utils import logger

class WakewordDetector:
    def __init__(self):
        download_models(model_names=["melspectrogram.tflite", "melspectrogram.onnx"])

        self.AUDIO = pyaudio.PyAudio()
        self.MIC_STREAM = self.AUDIO.open(format=constants.MIC_FORMAT, channels=constants.MIC_CHANNELS, rate=constants.MIC_RATE, input=True, frames_per_buffer=constants.MIC_CHUNK)
        self.MIC_CHUNK = constants.MIC_CHUNK
        self.OWW_MODEL = Model(
            wakeword_models=["./models/jeebeeya.onnx"],
            enable_speex_noise_suppression=constants.OPENWAKEWORD_NOISE_SUPPRESSION,
            vad_threshold = constants.OPENWAKEWORD_VAD_THRESHOLD,
            inference_framework=constants.OPENWAKEWORD_INFERENCE_FRAMEWORK
        )

        self.VOICE_RECORDER = VoiceRecorder(stream=self.MIC_STREAM
                                            , audio=self.AUDIO
                                            , output_dir=constants.VAD_OUTPUT_DIR
                                            , sec_for_min_record_time=constants.SEC_FOR_MIN_RECORD_TIME
                                            , sec_for_record_end_countdown=constants.SEC_FOR_RECORD_END_COUNTDOWN
                                            , record_channels=constants.RECORD_CHANNELS
                                            , record_format=constants.RECORD_FORMAT
                                            , record_rate=constants.RECORD_RATE
                                            , record_num_samples=constants.RECORD_NUM_SAMPLES
                                            , vad_confidence_threshold=constants.VAD_CONFIDENCE_THRESHOLD)
        self.STT_CONVERTER = STTConverter(model_size=constants.STT_MODEL_SIZE, input_dir=constants.VAD_OUTPUT_DIR, output_dir=constants.STT_OUTPUT_DIR)

        self.WAKEWORD_THRESHOLD = constants.WAKEUP_THRESHOLD    
        self.DISABLE_ACTIVATION_SOUND = constants.DISABLE_ACTIVATION_SOUND
        self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION = constants.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION  
        self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION
        
        

    def detect(self):
        logger.info("Wakeword Detection을 시작합니다.")
        while True:
            mic_audio = np.frombuffer(self.MIC_STREAM.read(self.MIC_CHUNK, exception_on_overflow = False), dtype=np.int16)
            prediction = self.OWW_MODEL.predict(mic_audio)

            # 예) prediction = {'jeebeeya': 0.0007940829}
            for mdl in prediction.keys():
                #if prediction[mdl] >= self.WAKEWORD_THRESHOLD:
                if True:
                    logger.info(f'\"{mdl}\" 모델이 감지되었습니다. 정확도: {prediction[mdl]}')

                    if not self.DISABLE_ACTIVATION_SOUND:
                        playBeep('./audios/activation.wav', self.AUDIO)

                    # output_file_name = self.VOICE_RECORDER.record()
                    output_file_name = "2024_11_10_17_36_45_output.wav"
                    self.STT_CONVERTER.convert(output_file_name)

                    logger.info(f"{self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION}초 뒤 Wakeword Detection을 다시 시작합니다.")
                    time.sleep(self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION)

                    self.OWW_MODEL.reset()
                    logger.info("Wakeword Detection을 다시 시작했습니다.")
                    break
