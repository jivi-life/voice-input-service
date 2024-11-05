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
import threading
import voice_recorder
from variables import glob_variables
from utils import logger

audio = pyaudio.PyAudio()
mic_stream = audio.open(format=constants.MIC_FORMAT, channels=constants.MIC_CHANNELS, rate=constants.MIC_RATE, input=True, frames_per_buffer=constants.MIC_CHUNK)

download_models(model_names=["melspectrogram.tflite", "melspectrogram.onnx"])

owwModel = Model(
    wakeword_models=["./models/jeebeeya.onnx"],
    enable_speex_noise_suppression=constants.OPENWAKEWORD_NOISE_SUPPRESSION,
    vad_threshold = constants.OPENWAKEWORD_VAD_THRESHOLD,
    inference_framework=constants.OPENWAKEWORD_INFERENCE_FRAMEWORK
)

if __name__ == "__main__":
    logger.info("Wakeword Detection을 시작합니다.")
    while True:
        if not glob_variables.recording_onair:
            mic_audio = np.frombuffer(mic_stream.read(constants.MIC_CHUNK, exception_on_overflow = False), dtype=np.int16)
            prediction = owwModel.predict(mic_audio)

            # 예) prediction = {'jeebeeya': 0.0007940829}
            for mdl in prediction.keys():
                if prediction[mdl] >= constants.WAKEUP_THRESHOLD:
                    logger.info(f'\"{mdl}\" 모델이 감지되었습니다. 정확도: {prediction[mdl]}')

                    if not constants.DISABLE_ACTIVATION_SOUND:
                        playBeep('./audios/activation.wav', audio)

                    glob_variables.recording_onair = True
                    recorder = threading.Thread(target=voice_recorder.recorder, args=(mic_stream,))
                    recorder.start()
                    recorder.join()

                    logger.info(f"{constants.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION}초 뒤 Wakeword Detection을 재시작합니다.")
                    time.sleep(constants.SEC_BETWEEN_RECORD_END_AND_NEXT_ACTIVATION)
                    
                    logger.info("Wakeword Detection을 재시작합니다.")
                    owwModel.reset()
                    break
