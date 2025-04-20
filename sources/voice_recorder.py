import pyaudio
import numpy as np
import torch
import os
import wave
import time
from utils import logger

class VoiceRecorder:
    def __init__(self, stream, audio, output_dir, sec_for_min_record_time, sec_for_record_end_countdown, record_channels, record_format, record_rate, record_num_samples, vad_confidence_threshold):
        self.AUDIO = audio
        
        model, utils = torch.hub.load(repo_or_dir='snakers4/silero-vad',
                              model='silero_vad',
                              force_reload=False)
        self.MODEL = model

        self.OUTPUT_DIR = output_dir
        if not os.path.exists(self.OUTPUT_DIR):
            os.makedirs(self.OUTPUT_DIR, exist_ok=True)
        
        self.STREAM = stream

        self.SEC_FOR_MIN_RECORD_TIME = sec_for_min_record_time
        self.SEC_FOR_RECORD_END_COUNTDOWN = sec_for_record_end_countdown
        self.RECORD_CHANNELS = record_channels
        self.RECORD_FORMAT = record_format
        self.RECORD_RATE = record_rate
        self.RECORD_NUM_SAMPLES = record_num_samples
        self.VAD_CONFIDENCE_THRESHOLD = vad_confidence_threshold

        self.record_data = []
        self.record_start_time = None
        self.record_end_countdown_start_time = None

    def int2float(self, sound):
        abs_max = np.abs(sound).max()
        sound = sound.astype('float32')
        if abs_max > 0:
            sound *= 1/32768
        sound = sound.squeeze()
        return sound
    
    def get_output_file_name(self):
        return time.strftime("%Y_%m_%d_%H_%M_%S") + '_output.wav'


    def stop_recording_and_save_audio(self):
        output_file_name = self.get_output_file_name()

        waveFile = wave.open(os.path.join(os.path.abspath(self.OUTPUT_DIR), output_file_name), 'wb')
        waveFile.setnchannels(self.RECORD_CHANNELS)
        waveFile.setsampwidth(self.AUDIO.get_sample_size(self.RECORD_FORMAT))
        waveFile.setframerate(self.RECORD_RATE)
        waveFile.writeframes(b''.join(self.record_data))
        waveFile.close()

        self.record_data = []
        logger.info("녹음을 종료합니다.")

        return output_file_name

    def record(self):
        self.record_start_time = time.time()
        self.record_end_countdown_start_time = None
        logger.info(f"녹음을 시작합니다. {self.record_start_time}")

        while True:
            audio_chunk = self.STREAM.read(self.RECORD_NUM_SAMPLES, exception_on_overflow = False)
        
            self.record_data.append(audio_chunk)
            audio_int16 = np.frombuffer(audio_chunk, np.int16)
            audio_float32 = self.int2float(audio_int16)

            new_confidence = self.MODEL(torch.from_numpy(audio_float32), self.RECORD_RATE).item()
    
            if new_confidence > self.VAD_CONFIDENCE_THRESHOLD:
                # 음성 감지
                self.record_end_countdown_start_time = None
            elif time.time() - self.record_start_time > self.SEC_FOR_MIN_RECORD_TIME \
                and (self.record_end_countdown_start_time is None \
                     or time.time() - self.record_end_countdown_start_time > self.SEC_FOR_RECORD_END_COUNTDOWN): 
                # 녹음 시작 후 최소 녹음 시간 초과 상태에서,
                if self.record_end_countdown_start_time is None:
                    # 더이상 음성이 감지되지 않음 - Stop countdown 시작
                    self.record_end_countdown_start_time = time.time()
                else:
                    # 녹음 종료 대기 시간 초과로 녹음 종료
                    return self.stop_recording_and_save_audio()