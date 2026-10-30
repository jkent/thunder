# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from . import Progress
from threading import Lock

class Statusbar:
    _tasks = []
    _lock = Lock()
    _active_task = None

    @classmethod
    def next_task(cls):
        with cls._lock:
            if cls._active_task == None or cls._active_task not in cls._tasks:
                if len(cls._tasks) > 0:
                    cls._active_task = cls._tasks[0]
            else:
                index = cls._active_task._task_id()
                cls._active_task = cls._tasks[index % len(cls._tasks)]
            return cls._active_task

    def __init__(self, status, items=None):
        cls = type(self)
        with cls._lock:
            cls._tasks.append(self)
            self._progress = None if items is None else Progress(items, 40, self._draw)
            self._status_text = status
            self._progress_text = ''
            self._is_done = False

    def __enter__(self):
        if self._progress is not None:
            self._progress.__enter__()
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        type(self)._tasks.remove(self)
        if self._progress is not None:
            self._progress.__exit__(exc_type, exc_val, exc_tb)
        self._status_text = ''
        self._is_done = True

    def _draw(self, text):
        self._progress_text = text

    def _task_id(self):
        cls = type(self)
        return cls._tasks.index(self) + 1

    def update(self, text, items=None):
        cls = type(self)
        with cls._lock:
            self._status_text = text
            if items is not None:
                self._progress = None if items is False else Progress(items, 40, self._draw)

    def add(self, increment):
        cls = type(self)
        with cls._lock:
            self._progress.add(increment)

    def get_items(self):
        cls = type(self)
        with cls._lock:
            current = f'{self._task_id()}/{len(cls._tasks)}: ' if len(cls._tasks) > 1 else ''
            return current + self._status_text, self._progress_text

    def is_done(self):
        with type(self)._lock:
            return self._is_done
