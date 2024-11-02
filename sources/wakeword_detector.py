import os
import platform
if platform.system() == "Windows":
    import pyaudiowpatch as pyaudio
else:
    import pyaudio
import numpy as np
from openwakeword.model import Model
import datetime
from utils.beep import playBeep
import threading
import voice_recorder
import sources.variables.const as const
import sources.variables.glob_variable as glob_variable

# Get microphone stream
audio = pyaudio.PyAudio()
mic_stream = audio.open(format=const.MIC_FORMAT, channels=const.MIC_CHANNELS, rate=const.MIC_RATE, input=True, frames_per_buffer=const.MIC_CHUNK)

owwModel = Model(
    wakeword_models=["./models/jeebeeya.onnx"],
    enable_speex_noise_suppression=const.OPENWAKEWORD_NOISE_SUPPRESSION,
    vad_threshold = const.OPENWAKEWORD_VAD_THRESHOLD,
    inference_framework=const.OPENWAKEWORD_INFERENCE_FRAMEWORK
)

if __name__ == "__main__":
    print("듣는 중...\n")
    
    while True:
        if not glob_variable.recording_onair:
            mic_audio = np.frombuffer(mic_stream.read(const.MIC_CHUNK, exception_on_overflow = False), dtype=np.int16)
            prediction = owwModel.predict(mic_audio)

            # 예) prediction = {'jeebeeya': 0.9999999999999999}
            for mdl in prediction.keys():
                if prediction[mdl] >= const.WAKEUP_THRESHOLD:
                    detect_time = datetime.datetime.now().strftime("%Y_%m_%d_%H_%M_%S")
                    print(f'\"{mdl}\" 모델 감지됨 : {detect_time}!')

                    if not const.DISABLE_ACTIVATION_SOUND:
                        playBeep('./audios/activation.wav', audio)

                    glob_variable.recording_onair = True
                    recorder = threading.Thread(target=voice_recorder.recorder, args=(mic_stream,))
                    recorder.start()
                    break
                
