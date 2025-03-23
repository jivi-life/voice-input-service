import numpy as np
import torch
import time
from utils import logger

class VoiceRecorder:
    def __init__(self, stream, audio, sec_for_min_record_time, sec_for_record_end_countdown, record_channels, record_format, record_rate, record_num_samples, vad_confidence_threshold):
        self.AUDIO = audio
        
        model, utils = torch.hub.load(repo_or_dir='snakers4/silero-vad',
                              model='silero_vad',
                              force_reload=False)
        self.MODEL = model
        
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

    def stop_recording(self):
        # Combine all audio chunks into one byte string
        audio_data = b''.join(self.record_data)
        self.record_data = []
        logger.info("녹음을 종료합니다.")
        return audio_data

    def record(self):
        logger.info("녹음을 시작합니다.")

        self.record_start_time = time.time()
        self.record_end_countdown_start_time = None

        while True:
            audio_chunk = self.STREAM.read(self.RECORD_NUM_SAMPLES, exception_on_overflow = False)
        
            self.record_data.append(audio_chunk)
            audio_int16 = np.frombuffer(audio_chunk, np.int16)
            audio_float32 = self.int2float(audio_int16)

            new_confidence = self.MODEL(torch.from_numpy(audio_float32), self.RECORD_RATE).item()
    
            if new_confidence > self.VAD_CONFIDENCE_THRESHOLD:
                self.record_end_countdown_start_time = None
            elif time.time() - self.record_start_time > self.SEC_FOR_MIN_RECORD_TIME \
                and (self.record_end_countdown_start_time is None or time.time() - self.record_end_countdown_start_time > self.SEC_FOR_RECORD_END_COUNTDOWN):
                if self.record_end_countdown_start_time is None:
                    self.record_end_countdown_start_time = time.time()
                else:
                    return self.stop_recording()