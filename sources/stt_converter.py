import time
import os
from faster_whisper import WhisperModel
from utils import logger

class STTConverter: 
    def __init__(self, model_size, input_dir, output_dir):
        self.MODEL = WhisperModel(model_size, device="cpu", compute_type="int8", cpu_threads=4)
        self.INPUT_DIR = input_dir
        self.OUTPUT_DIR = output_dir

        if not os.path.exists(self.OUTPUT_DIR):
            os.makedirs(self.OUTPUT_DIR, exist_ok=True)

    def convert(self, file_name):
        file_path = self.INPUT_DIR + "/" + file_name    
        logger.info(f"STT를 시작합니다. 대상파일 : {file_path}")

        segments, info = self.MODEL.transcribe(file_path, beam_size=5, language="ko")

        output_file_path = self.OUTPUT_DIR + "/" + file_path.split("/")[-1].replace(".wav", ".txt")
        logger.info(f"결과 텍스트 파일을 생성합니다. 경로 : {output_file_path}")
        text_file_generation_start_time = time.time()

        with open(output_file_path, "w") as f:
            for segment in segments:
                f.write(segment.text)

        logger.info(f"결과 텍스트 파일을 생성했습니다. 소요시간 : {time.time() - text_file_generation_start_time}초")
        logger.info(f"STT를 완료했습니다.")
    
    def wav2string(self, file_name):
        file_path = self.INPUT_DIR + "/" + file_name    
        logger.info(f"STT를 시작합니다. 대상파일 : {file_path}")

        segments, info = self.MODEL.transcribe(file_path, beam_size=5, language="ko")
        text_data = "".join([segment.text for segment in segments])

        logger.info(f"STT를 완료했습니다.")
        return text_data