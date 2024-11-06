import wakeword_detector
import threading
if __name__ == "__main__":
    threading.Thread(target=wakeword_detector.detect).start()