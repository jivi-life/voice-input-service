from watchdog.observers import Observer
from watchdog.events import FileSystemEventHandler
from utils import logger

class FileHandler(FileSystemEventHandler):
    def __init__(self, create_callback, modify_callback, delete_callback):
        self.create_callback = create_callback
        self.modify_callback = modify_callback
        self.delete_callback = delete_callback

    def on_created(self, event):
        if not event.is_directory:
            logger.info(f"새 파일이 추가되었습니다. {event.src_path}")
            if self.create_callback is not None:
                self.create_callback(event.src_path)
            
    def on_modified(self, event):
        if not event.is_directory:
            logger.info(f"새 파일이 수정되었습니다. {event.src_path}")
            if self.modify_callback is not None:
                self.modify_callback(event.src_path)
            
    def on_deleted(self, event):
        if not event.is_directory:
            logger.info(f"새 파일이 삭제되었습니다. {event.src_path}")
            if self.delete_callback is not None:
                self.delete_callback(event.src_path)

def watch(path, create_callback, modify_callback, delete_callback):
    event_handler = FileHandler(create_callback, modify_callback, delete_callback)
    observer = Observer()
    observer.schedule(event_handler, path, recursive=False)
    observer.start()