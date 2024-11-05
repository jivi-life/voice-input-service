from datetime import datetime

def info(msg):
    log_time = datetime.now().strftime("%Y_%m_%d_%H_%M_%S")
    print(f"[INFO] [{log_time}] {msg}")

def error(msg):
    log_time = datetime.now().strftime("%Y_%m_%d_%H_%M_%S")
    print(f"[ERROR] [{log_time}] {msg}")