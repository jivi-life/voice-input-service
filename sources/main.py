from wakeword_detector import WakewordDetector
import audio_file_watcher as audio_file_watcher
import threading

if __name__ == "__main__":
    threading.Thread(target=WakewordDetector().detect).start()