# vision/camera.py — 相机模块 (支持 Picamera2 和 OpenCV 回退)
# v2: 集成畸变校正标定

import cv2
import numpy as np
import time
import threading
import os
from config import CAMERA_WIDTH, CAMERA_HEIGHT, CAMERA_FPS

# 导入标定模块
try:
    from camera_calibration import CameraCalibration
    CALIB_FILE = os.path.join(os.path.dirname(__file__), "calib_data.pkl")
except ImportError:
    CameraCalibration = None
    CALIB_FILE = None


class Camera:
    """相机封装 — 优先Picamera2，回退OpenCV，自动加载畸变校正"""

    def __init__(self, width=CAMERA_WIDTH, height=CAMERA_HEIGHT,
                 fps=CAMERA_FPS, enable_calib=True):
        self.width = width
        self.height = height
        self.fps = fps
        self.cap = None
        self._picam2 = None
        self._frame = None
        self._lock = threading.Lock()
        self._running = False
        self._use_picam2 = False

        # 畸变校正
        self.calib = None
        self._use_calib = enable_calib
        if enable_calib and CameraCalibration is not None:
            self.calib = CameraCalibration()
            if os.path.exists(CALIB_FILE):
                self.calib.load(CALIB_FILE)
                print("[Camera] 已加载标定数据（畸变校正就绪）")
            else:
                print("[Camera] ⚠ 未找到标定文件，使用未校正图像")

    def open(self):
        """打开相机"""
        try:
            from picamera2 import Picamera2
            self._picam2 = Picamera2()
            config = self._picam2.create_preview_configuration(
                main={"size": (self.width, self.height),
                       "format": "RGB888"}
            )
            self._picam2.configure(config)
            self._picam2.start()
            self._use_picam2 = True
            print("[Camera] 使用 Picamera2")
            time.sleep(0.5)
            return True
        except Exception as e:
            print(f"[Camera] Picamera2 不可用 ({e}), 回退OpenCV")

        self.cap = cv2.VideoCapture(0)
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, self.width)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, self.height)
        self.cap.set(cv2.CAP_PROP_FPS, self.fps)
        self.cap.set(cv2.CAP_PROP_FOURCC,
                      cv2.VideoWriter_fourcc(*"MJPG"))

        if not self.cap.isOpened():
            print("[Camera] 无法打开摄像头")
            return False

        for _ in range(10):
            self.cap.read()
        self._use_picam2 = False
        print(f"[Camera] OpenCV ({self.width}x{self.height})")
        return True

    def read(self, raw=False):
        """
        读取一帧 (BGR格式)。
        raw=True: 返回原始帧，不做畸变校正
        """
        if self._use_picam2:
            frame_rgb = self._picam2.capture_array()
            if frame_rgb is not None:
                frame = cv2.cvtColor(frame_rgb, cv2.COLOR_RGB2BGR)
            else:
                return None
        else:
            if self.cap and self.cap.isOpened():
                ret, frame = self.cap.read()
                if not ret:
                    return None
            else:
                return None

        # 畸变校正
        if not raw and self._use_calib and self.calib is not None:
            frame = self.calib.undistort(frame)

        return frame

    def close(self):
        """关闭相机"""
        self._running = False
        if self._picam2:
            self._picam2.stop()
        if self.cap:
            self.cap.release()
        print("[Camera] 已关闭")

    # ---- 标定相关 ----
    def run_calibration(self):
        """运行交互式标定流程"""
        if CameraCalibration is None:
            print("❌ 标定模块不可用")
            return None
        from camera_calibration import calibrate_interactive
        calib = calibrate_interactive(self)
        if calib is not None:
            self.calib = calib
            self._use_calib = True
        return calib

    @property
    def is_calibrated(self):
        return (self.calib is not None and self.calib.is_calibrated)


class CameraStream:
    """独立线程持续抓帧"""

    def __init__(self, camera, buffer_size=2):
        self.camera = camera
        self._frame = None
        self._lock = threading.Lock()
        self._running = False
        self._thread = None

    def start(self):
        self._running = True
        self._thread = threading.Thread(target=self._run, daemon=True)
        self._thread.start()
        print("[CameraStream] 已启动")

    def _run(self):
        while self._running:
            frame = self.camera.read()
            if frame is not None:
                with self._lock:
                    self._frame = frame
            else:
                time.sleep(0.005)

    def read(self):
        with self._lock:
            return self._frame

    def stop(self):
        self._running = False
        if self._thread:
            self._thread.join(timeout=1.0)
        print("[CameraStream] 已停止")
