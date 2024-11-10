from faster_whisper import WhisperModel
from utils import logger

model_size = "medium"
model = WhisperModel(model_size, device="cpu", compute_type="int8")

def convert(file_path):
    logger.info(f"STT를 시작합니다. 대상파일 : {file_path}")

    segments, info = model.transcribe(file_path, beam_size=5, language="ko")

    for segment in segments:
        logger.info("[%.2fs -> %.2fs] %s" % (segment.start, segment.end, segment.text))

    logger.info(f"STT를 완료했습니다.")