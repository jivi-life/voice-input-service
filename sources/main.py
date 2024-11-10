from wakeword_detector import WakewordDetector
import audio_file_watcher as audio_file_watcher
import threading
import os

if __name__ == "__main__":
    os.environ['OMP_NUM_THREADS'] = '1'
    os.environ['KMP_DUPLICATE_LIB_OK']='True'
    threading.Thread(target=WakewordDetector().detect).start()