import os
import platform

import torch
if platform.system() == "Windows":
    import pyaudiowpatch as pyaudio
else:
    import pyaudio
import numpy as np
from openwakeword.model import Model
from openwakeword.utils import download_models
import datetime
from utils.beep import playBeep
import threading
import voice_recorder
from variables import const, glob_variable
from utils import logger

audio = pyaudio.PyAudio()
mic_stream = audio.open(format=const.MIC_FORMAT, channels=const.MIC_CHANNELS, rate=const.MIC_RATE, input=True, frames_per_buffer=const.MIC_CHUNK)

download_models(model_names=["melspectrogram.tflite", "melspectrogram.onnx"])

owwModel = Model(
    wakeword_models=["./models/jeebeeya.onnx"],
    enable_speex_noise_suppression=const.OPENWAKEWORD_NOISE_SUPPRESSION,
    vad_threshold = const.OPENWAKEWORD_VAD_THRESHOLD,
    inference_framework=const.OPENWAKEWORD_INFERENCE_FRAMEWORK
)

if __name__ == "__main__":
    logger.info("듣기 시작")

    logger.info(np.__version__)
    logger.info(torch.__version__)
    
    while True:
        if not glob_variable.recording_onair:
            mic_audio = np.frombuffer(mic_stream.read(const.MIC_CHUNK, exception_on_overflow = False), dtype=np.int16)
            prediction = owwModel.predict(mic_audio)

            # 예) prediction = {'jeebeeya': 0.9999999999999999}
            for mdl in prediction.keys():
                if prediction[mdl] >= const.WAKEUP_THRESHOLD:
                    logger.info(f'\"{mdl}\" 모델 감지')

                    if not const.DISABLE_ACTIVATION_SOUND:
                        playBeep('./audios/activation.wav', audio)

                    glob_variable.recording_onair = True
                    recorder = threading.Thread(target=voice_recorder.recorder, args=(mic_stream,))
                    recorder.start()
                    break
                
