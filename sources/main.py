import stt_converter
import wakeword_detector
import audio_file_watcher as audio_file_watcher
import threading
from variables import constants

if __name__ == "__main__":
    threading.Thread(target=wakeword_detector.detect).start()