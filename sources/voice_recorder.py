import pyaudio
import numpy as np
import torch
import os
import wave
import time
from variables import const, glob_variable

audio = pyaudio.PyAudio()
model, utils = torch.hub.load(repo_or_dir='snakers4/silero-vad',
                              model='silero_vad',
                              force_reload=False)

if not os.path.exists(const.OUTPUT_DIR):
    os.makedirs(const.OUTPUT_DIR, exist_ok=True)

def validate(model,
             inputs: torch.Tensor):
    with torch.no_grad():
        outs = model(inputs)
    return outs

def int2float(sound):
    abs_max = np.abs(sound).max()
    sound = sound.astype('float32')
    if abs_max > 0:
        sound *= 1/32768
    sound = sound.squeeze()
    return sound

def stop_recording_and_save_audio(output_dir):
    glob_variable.recording_onair = False
    
    output_file_name = time.strftime("%Y_%m_%d_%H_%M_%S") + '_output.wav'

    waveFile = wave.open(os.path.join(os.path.abspath(output_dir), output_file_name), 'wb')
    waveFile.setnchannels(const.RECORD_CHANNELS)
    waveFile.setsampwidth(audio.get_sample_size(const.RECORD_FORMAT))
    waveFile.setframerate(const.RECORD_RATE)
    waveFile.writeframes(b''.join(glob_variable.record_data))
    waveFile.close()

    glob_variable.record_data = []
    record_end_time = time.strftime("%Y_%m_%d_%H_%M_%S")
    print(f'녹음 종료 : {record_end_time}')


def recorder(stream):
    record_start_time = time.strftime("%Y_%m_%d_%H_%M_%S")
    print(f'녹음 시작 : {record_start_time}')

    glob_variable.record_data = []
    
    record_start_time = time.time()

    while glob_variable.recording_onair:
        audio_chunk = stream.read(const.RECORD_NUM_SAMPLES, exception_on_overflow = False)
    
        glob_variable.record_data.append(audio_chunk)
        audio_int16 = np.frombuffer(audio_chunk, np.int16)
        audio_float32 = int2float(audio_int16)

        new_confidence = model(torch.from_numpy(audio_float32), const.RECORD_RATE).item()

        print(new_confidence)

        if new_confidence < const.VAD_CONFIDENCE_THRESHOLD and time.time() - record_start_time > const.VAD_MIN_RECORD_TIME:
            stop_recording_and_save_audio(const.OUTPUT_DIR)
            break