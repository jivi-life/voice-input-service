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
import os
from device_manager_client import DeviceManagerClient

class WakewordDetector:
    def __init__(self):
        model_path = os.path.join(os.path.dirname(__file__), "../models/jeebeeya.onnx")
        download_models(model_names=["melspectrogram.tflite", "melspectrogram.onnx"])

        self.AUDIO = pyaudio.PyAudio()
        self.MIC_STREAM = self.AUDIO.open(format=constants.MIC_FORMAT, channels=constants.MIC_CHANNELS, rate=constants.MIC_RATE, input=True, frames_per_buffer=constants.MIC_CHUNK)
        self.MIC_CHUNK = constants.MIC_CHUNK
        self.OWW_MODEL = Model(
            # wakeword_models=["./models/jeebeeya.onnx"],
            wakeword_models=[model_path],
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

        self.STT_CONVERTER = STTConverter(model_size=constants.STT_MODEL_SIZE
                                          , input_dir=constants.VAD_OUTPUT_DIR
                                          , output_dir=constants.STT_OUTPUT_DIR)

        self.WAKEWORD_THRESHOLD = constants.WAKEUP_THRESHOLD    
        self.DISABLE_ACTIVATION_SOUND = constants.DISABLE_ACTIVATION_SOUND
        self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION = constants.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION

        self.DM_CLIENT = DeviceManagerClient()
        
    def detect(self):
        logger.info("Wakeword Detection을 시작합니다.")
        first_flag = True
        while True:
            mic_audio = np.frombuffer(self.MIC_STREAM.read(self.MIC_CHUNK, exception_on_overflow = False), dtype=np.int16)
            prediction = self.OWW_MODEL.predict(mic_audio)

            if (first_flag ==True):
                first_flag = False
                logger.info(prediction)
            # 예) prediction = {'jeebeeya': 0.0007940829}
            for mdl in prediction.keys():
                if prediction[mdl] >= self.WAKEWORD_THRESHOLD:
                    logger.info(f'\"{mdl}\" 모델이 감지되었습니다. 정확도: {prediction[mdl]}')

                    if not self.DISABLE_ACTIVATION_SOUND:
                        activation_audio_path = os.path.join(os.path.dirname(__file__), "../audios/activation.wav")
                        playBeep(activation_audio_path, self.AUDIO)

                    output_file_name = self.VOICE_RECORDER.record()
                    self.STT_CONVERTER.convert(output_file_name)
                    
                    segments = self.STT_CONVERTER.wav2string(output_file_name)
                    logger.info(f"STT 결과 : {segments}")

                    ## TODO : 기기명이나 기기이름 받아 사용하도록 수정 필요
                    my_device_id = '0x70b3d52b6005b65d'

                    if "켜줘" in segments:
                        logger.info("켜줘")
                        self.DM_CLIENT.request_set_device_status(my_device_id, '{"state":"ON"}')
                    if "꺼줘" in segments:
                        logger.info("꺼줘")
                        self.DM_CLIENT.request_set_device_status(my_device_id, '{"state":"OFF"}')
                    if "이름 설정" in segments:
                        logger.info("이름 설정")
                        self.DM_CLIENT.request_set_device_name(my_device_id, '나의 콘센트')
                        list = self.DM_CLIENT.get_device_id_name_list()
                        logger.info(f"Device ID Name List: {list}")
                    if "삭제해" in segments:
                        logger.info("삭제해")
                        self.DM_CLIENT.request_remove_device(my_device_id, False, False)
                        list = self.DM_CLIENT.get_device_id_name_list()
                        logger.info(f"Device ID Name List: {list}")
                    if "연결해" in segments:
                        logger.info("연결해")
                        self.DM_CLIENT.request_zigbee_permit_join(30)

                    logger.info(f"{self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION}초 뒤 Wakeword Detection을 다시 시작합니다.")
                    time.sleep(self.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION)

                    self.OWW_MODEL.reset()
                    logger.info("Wakeword Detection을 다시 시작했습니다.")
                    first_flag = True
                    break


