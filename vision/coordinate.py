# vision/coordinate.py — 坐标变换模块 v2
# 优先使用标定数据，回退简化投影

import numpy as np
import cv2
import os
from config import (
    CAMERA_WIDTH, CAMERA_HEIGHT,
    CAMERA_FOV_H, CAMERA_FOV_V,
    CAMERA_HEIGHT_MM,
)

try:
    from camera_calibration import CameraCalibration
    CALIB_FILE = os.path.join(os.path.dirname(__file__), "calib_data.pkl")
except ImportError:
    CameraCalibration = None
    CALIB_FILE = None


class CoordinateTransformer:
    """相机像素 → 世界坐标 (mm)，优先使用标定数据"""

    def __init__(self, camera_height_mm=CAMERA_HEIGHT_MM,
                 fov_h=CAMERA_FOV_H, fov_v=CAMERA_FOV_V):
        self.camera_height = camera_height_mm
        self.fov_h = fov_h
        self.fov_v = fov_v
        self.img_w = CAMERA_WIDTH
        self.img_h = CAMERA_HEIGHT

        # 尝试加载标定数据
        self.calib = None
        if CameraCalibration is not None:
            self.calib = CameraCalibration()
            if os.path.exists(CALIB_FILE):
                self.calib.load(CALIB_FILE)
                if self.calib.is_perspective_calibrated:
                    print("[Coord] 已加载透视变换标定")
                else:
                    print("[Coord] ⚠ 无透视变换标定，使用简化投影")

        # 相机在车体上的偏移
        self.camera_offset_x = 0
        self.camera_offset_y = 80

        # 车体当前世界位姿
        self.car_x = 0.0
        self.car_y = 0.0
        self.car_yaw = 0.0

    def pixel_to_world(self, px, py):
        """像素 → 世界坐标 (mm)"""
        # 优先使用标定数据
        if self.calib is not None and self.calib.is_perspective_calibrated:
            result = self.calib.pixel_to_world(px, py)
            if result is not None:
                wx, wy = result
                return (wx + self.car_x + self.camera_offset_x,
                        wy + self.car_y + self.camera_offset_y)

        # 回退简化投影
        wx, wy = self._pixel_to_world_simple(px, py)
        return (wx + self.car_x + self.camera_offset_x,
                wy + self.car_y + self.camera_offset_y)

    def _pixel_to_world_simple(self, px, py):
        """简化三角投影 (无标定时使用)"""
        dx_px = px - self.img_w / 2.0
        dy_px = py - self.img_h / 2.0

        deg_per_px_x = self.fov_h / self.img_w
        deg_per_px_y = self.fov_v / self.img_h

        angle_x = dx_px * deg_per_px_x * np.pi / 180.0
        angle_y = dy_px * deg_per_px_y * np.pi / 180.0

        tilt = 45.0 * np.pi / 180.0
        dist = self.camera_height * np.tan(np.pi / 2 - tilt + angle_y)
        world_x = dist * np.tan(angle_x)
        world_y = dist

        return world_x, world_y

    def world_to_pixel(self, wx, wy):
        """世界坐标 → 像素 (用于可视化)"""
        if self.calib is not None and self.calib.is_perspective_calibrated:
            wx_rel = wx - self.car_x - self.camera_offset_x
            wy_rel = wy - self.car_y - self.camera_offset_y
            result = self.calib.world_to_pixel(wx_rel, wy_rel)
            if result is not None:
                return result

        # 简化逆投影
        wx_rel = wx - self.car_x - self.camera_offset_x
        wy_rel = wy - self.car_y - self.camera_offset_y

        tilt = 45.0 * np.pi / 180.0
        dist = np.sqrt(wx_rel ** 2 + wy_rel ** 2)
        if dist < 1:
            return int(self.img_w / 2), int(self.img_h / 2)

        angle_y = np.arctan2(self.camera_height, dist) - tilt
        deg_per_px_y = self.fov_v / self.img_h
        dy_px = angle_y / (deg_per_px_y * np.pi / 180.0)

        angle_x = np.arctan2(wx_rel, wy_rel) if wy_rel != 0 else 0
        deg_per_px_x = self.fov_h / self.img_w
        dx_px = angle_x / (deg_per_px_x * np.pi / 180.0)

        return (int(self.img_w / 2 + dx_px),
                int(self.img_h / 2 + dy_px))

    def set_car_pose(self, x_mm, y_mm, yaw_deg):
        """更新车体当前位姿"""
        self.car_x = x_mm
        self.car_y = y_mm
        self.car_yaw = yaw_deg

    @staticmethod
    def distance_mm(p1, p2):
        return np.sqrt((p1[0] - p2[0]) ** 2 + (p1[1] - p2[1]) ** 2)

    @staticmethod
    def angle_between(p_from, p_to):
        dx = p_to[0] - p_from[0]
        dy = p_to[1] - p_from[1]
        return np.arctan2(dx, dy) * 180.0 / np.pi
