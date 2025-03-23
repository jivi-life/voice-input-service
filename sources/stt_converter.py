from faster_whisper import WhisperModel
from utils import logger
import numpy as np

class STTConverter: 
    def __init__(self, model_size):
        self.MODEL = WhisperModel(model_size, device="cpu", compute_type="int8", cpu_threads=4)

    def convert(self, audio_data):
        logger.info("STT를 시작합니다.")
        
        # Convert audio data to numpy array
        audio_array = np.frombuffer(audio_data, dtype=np.int16)
        
        # Convert to float32 and normalize
        audio_float = audio_array.astype(np.float32) / 32768.0
        
        segments, info = self.MODEL.transcribe(audio_float, beam_size=5, language="ko")
        
        # Combine all segments into one text
        text = " ".join([segment.text for segment in segments])
        
        logger.info("STT를 완료했습니다.")
        return text