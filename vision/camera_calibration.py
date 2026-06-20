# vision/camera_calibration.py — 相机标定模块
# 内参标定(畸变校正) + 外参标定(透视变换)

import cv2
import numpy as np
import pickle
import os
import glob

CALIB_FILE = os.path.join(os.path.dirname(__file__), "calib_data.pkl")


class CameraCalibration:
    """相机标定：内参(畸变) + 外参(透视变换)"""

    def __init__(self):
        self.camera_matrix = None      # 3x3 内参矩阵
        self.dist_coeffs = None        # 畸变系数 (k1,k2,p1,p2,k3)
        self.map_x = None              # 畸变校正映射 X
        self.map_y = None              # 畸变校正映射 Y
        self.perspective_matrix = None # 透视变换矩阵
        self.perspective_inv = None    # 透视逆变换

    # ================================================================
    #  内参标定 (棋盘格法)
    # ================================================================
    def calibrate_intrinsic(self, images_or_camera, pattern_size=(9, 6),
                             square_size=25.0, save=True):
        """
        用棋盘格标定相机内参。
        images_or_camera: 图片路径列表 或 Camera实例
        pattern_size: 棋盘格内角点 (列, 行)
        square_size: 每格边长 mm

        步骤:
          1. 打印棋盘格 (A4纸)
          2. 从不同角度拍15-30张照片
          3. 传入图片列表调用此函数
        """
        objp = np.zeros((pattern_size[0] * pattern_size[1], 3), np.float32)
        objp[:, :2] = np.mgrid[0:pattern_size[0],
                                0:pattern_size[1]].T.reshape(-1, 2)
        objp *= square_size

        obj_points = []   # 世界坐标系点
        img_points = []   # 图像坐标系点
        img_shape = None

        images = self._get_images(images_or_camera)

        for img in images:
            gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
            img_shape = gray.shape[::-1]

            ret, corners = cv2.findChessboardCorners(
                gray, pattern_size,
                cv2.CALIB_CB_ADAPTIVE_THRESH +
                cv2.CALIB_CB_FAST_CHECK +
                cv2.CALIB_CB_NORMALIZE_IMAGE
            )

            if ret:
                # 亚像素精化
                criteria = (cv2.TERM_CRITERIA_EPS +
                            cv2.TERM_CRITERIA_MAX_ITER, 30, 0.001)
                corners_sub = cv2.cornerSubPix(gray, corners, (11, 11),
                                                (-1, -1), criteria)

                obj_points.append(objp)
                img_points.append(corners_sub)

                # 绘制角点
                cv2.drawChessboardCorners(img, pattern_size,
                                          corners_sub, ret)

        if len(obj_points) == 0:
            print("❌ 未检测到任何棋盘格角点！")
            return False

        print(f"✅ 成功检测 {len(obj_points)}/{len(images)} 张棋盘格")

        # 标定
        ret, mtx, dist, rvecs, tvecs = cv2.calibrateCamera(
            obj_points, img_points, img_shape, None, None)

        self.camera_matrix = mtx
        self.dist_coeffs = dist

        # 计算重投影误差
        total_error = 0
        for i in range(len(obj_points)):
            proj, _ = cv2.projectPoints(obj_points[i], rvecs[i],
                                         tvecs[i], mtx, dist)
            error = cv2.norm(img_points[i], proj, cv2.NORM_L2)
            total_error += error
        mean_error = total_error / len(obj_points)
        print(f"  重投影误差: {mean_error:.4f} px")
        print(f"  相机矩阵:\n{mtx}")
        print(f"  畸变系数: {dist.ravel()}")

        # 生成畸变校正映射表
        self._build_undistort_maps(img_shape)

        if save:
            self.save()
        return True

    def _build_undistort_maps(self, img_shape):
        """预计算畸变校正查找表 (加速)"""
        if self.camera_matrix is None:
            return
        new_mtx, _ = cv2.getOptimalNewCameraMatrix(
            self.camera_matrix, self.dist_coeffs, img_shape, 1, img_shape)
        self.map_x, self.map_y = cv2.initUndistortRectifyMap(
            self.camera_matrix, self.dist_coeffs, None,
            new_mtx, img_shape, cv2.CV_32FC1)

    def _get_images(self, source):
        """获取标定图像列表"""
        if isinstance(source, list):
            # 文件路径列表
            images = [cv2.imread(p) for p in source]
            return [img for img in images if img is not None]

        # Camera 实例 — 交互式采集
        images = []
        print("📷 交互式标定图像采集")
        print("  按 SPACE 拍照, 按 ESC 结束")
        print("  请从不同角度拍摄棋盘格 (建议15-30张)")

        while True:
            frame = source.read()
            if frame is None:
                continue
            cv2.imshow("Calibration Capture", frame)

            key = cv2.waitKey(1) & 0xFF
            if key == 32:  # SPACE
                images.append(frame.copy())
                print(f"  已采集 {len(images)} 张")
            elif key == 27:  # ESC
                break

        cv2.destroyAllWindows()
        print(f"共采集 {len(images)} 张标定图")
        return images

    def undistort(self, frame):
        """对单帧进行畸变校正 (使用预计算查找表, 实时)"""
        if self.map_x is not None and self.map_y is not None:
            return cv2.remap(frame, self.map_x, self.map_y,
                             cv2.INTER_LINEAR)
        elif self.camera_matrix is not None:
            return cv2.undistort(frame, self.camera_matrix,
                                 self.dist_coeffs)
        return frame  # 未标定，原样返回

    # ================================================================
    #  外参标定 (透视变换 → 世界坐标)
    # ================================================================
    def calibrate_perspective(self, image_points, world_points):
        """
        标定透视变换矩阵 (像素 → 世界坐标 mm)。

        image_points: 4个图像像素坐标 [(px,py), ...]
        world_points: 4个对应的世界坐标 [(wx,wy), ...] 单位mm

        建议用场地四角或已知距离的标志点。
        """
        src = np.array(image_points, dtype=np.float32)
        dst = np.array(world_points, dtype=np.float32)
        self.perspective_matrix = cv2.getPerspectiveTransform(src, dst)
        self.perspective_inv = cv2.getPerspectiveTransform(dst, src)
        print("✅ 透视变换矩阵已标定")
        return self.perspective_matrix

    def pixel_to_world(self, px, py):
        """像素 → 世界坐标 (mm)"""
        if self.perspective_matrix is None:
            return None
        pt = np.array([[px, py]], dtype=np.float32)
        result = cv2.perspectiveTransform(pt.reshape(1, 1, 2),
                                           self.perspective_matrix)
        return result[0][0]

    def world_to_pixel(self, wx, wy):
        """世界坐标 → 像素 (用于可视化)"""
        if self.perspective_inv is None:
            return None
        pt = np.array([[wx, wy]], dtype=np.float32)
        result = cv2.perspectiveTransform(pt.reshape(1, 1, 2),
                                           self.perspective_inv)
        return tuple(result[0][0].astype(int))

    # ================================================================
    #  持久化
    # ================================================================
    def save(self, path=None):
        """保存标定数据到文件"""
        if path is None:
            path = CALIB_FILE
        data = {
            "camera_matrix": self.camera_matrix,
            "dist_coeffs": self.dist_coeffs,
            "perspective_matrix": self.perspective_matrix,
            "perspective_inv": self.perspective_inv,
        }
        with open(path, "wb") as f:
            pickle.dump(data, f)
        print(f"💾 标定数据已保存: {path}")

    def load(self, path=None):
        """加载标定数据"""
        if path is None:
            path = CALIB_FILE
        if not os.path.exists(path):
            print(f"⚠ 标定文件不存在: {path}")
            return False
        with open(path, "rb") as f:
            data = pickle.load(f)
        self.camera_matrix = data.get("camera_matrix")
        self.dist_coeffs = data.get("dist_coeffs")
        self.perspective_matrix = data.get("perspective_matrix")
        self.perspective_inv = data.get("perspective_inv")

        # 重建畸变校正映射
        if self.camera_matrix is not None:
            from config import CAMERA_WIDTH, CAMERA_HEIGHT
            self._build_undistort_maps((CAMERA_WIDTH, CAMERA_HEIGHT))

        print(f"📂 标定数据已加载: {path}")
        return True

    @property
    def is_calibrated(self):
        """是否已完成内参标定"""
        return self.camera_matrix is not None

    @property
    def is_perspective_calibrated(self):
        """是否已完成透视变换标定"""
        return self.perspective_matrix is not None


# ===== 快捷标定函数 =====

def calibrate_interactive(camera_instance):
    """
    交互式标定流程:
    1. 内参标定 (棋盘格)
    2. 外参标定 (4个角点)
    3. 保存到 calib_data.pkl
    """
    calib = CameraCalibration()

    print("\n" + "=" * 50)
    print("  相机标定流程")
    print("=" * 50)

    # Step 1: 内参标定
    print("\n[步骤1] 内参标定 (畸变校正)")
    print("  请准备棋盘格, 按 SPACE 拍照, ESC 结束")
    input("  按 Enter 开始...")

    calib.calibrate_intrinsic(camera_instance)

    # Step 2: 外参标定
    print("\n[步骤2] 外参标定 (透视变换)")
    print("  请将车放在场地HOME区")
    print("  在画面中标记4个已知世界坐标的点")

    # 获取一帧
    frame = camera_instance.read()
    if frame is None:
        print("❌ 无法获取图像")
        return None

    # 校正畸变
    frame = calib.undistort(frame)

    # 手动选点
    img_points = []
    world_points_default = [
        (-500, 0),    # 左前
        (500, 0),     # 右前
        (-500, 1000), # 左远
        (500, 1000),  # 右远
    ]

    def mouse_callback(event, x, y, flags, param):
        if event == cv2.EVENT_LBUTTONDOWN and len(img_points) < 4:
            img_points.append((x, y))
            print(f"  点 {len(img_points)}: ({x}, {y})")

    cv2.namedWindow("Select 4 points")
    cv2.setMouseCallback("Select 4 points", mouse_callback)

    print("  请按顺序点击4个角点 (左上→右上→左下→右下)")
    while len(img_points) < 4:
        display = frame.copy()
        for i, pt in enumerate(img_points):
            cv2.circle(display, pt, 5, (0, 255, 0), -1)
            cv2.putText(display, str(i + 1), (pt[0] + 10, pt[1]),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
        cv2.imshow("Select 4 points", display)
        cv2.waitKey(20)

    cv2.destroyAllWindows()

    calib.calibrate_perspective(img_points, world_points_default)

    # 保存
    calib.save()
    print("\n✅ 标定完成!")
    return calib


if __name__ == "__main__":
    from camera import Camera

    cam = Camera()
    if cam.open():
        calibrate_interactive(cam)
        cam.close()
