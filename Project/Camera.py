import time
import cv2
import Vision
import numpy as np
from collections import Counter


class Camera:

    def __init__(self, src=0):
        self.src = src
        self.center = (290, 150)
        (self.grabbed, self.frame) = (None, None)

    # 启动相机
    def start(self):
        self.stream = cv2.VideoCapture(self.src)
        if self.stream.isOpened():

            print("cam is ready")
        # 预热相机
        for _ in range(1):
            # read():捕获帧信息 return:retval:帧捕获是否成功 image:捕获到的帧
            (self.grabbed, self.frame) = self.stream.read()
        print(self.frame)

    # 关闭相机
    def close(self):
        self.stream.release()
        # cv2.destroyAllWindows()

    # 扫码读取任务id
    '''
    def qr_scan(self):
        max_attempts = 3
        max_frames = 15

        attempts = 0
        while attempts < max_attempts:
            frames_count = 0
            while frames_count < max_frames:
                (self.grabbed, self.frame) = self.stream.read()
                task_id = Vision.qr_scan(frame=self.frame)
            print(task_id)
                if task_id is not None:
                    return task_id
                frames_count += 1
            attempts += 1

    print("TimeoutError")
        return 1
    '''

    def qr_scan(self, use_timeout=False):
        max_attempts = 3
        max_frames = 15

        attempts = 0
        while True:
            frames_count = 0
            while True:
                (self.grabbed, self.frame) = self.stream.read()
                task_id = Vision.qr_scan(frame=self.frame)

                print(task_id)
                if task_id is not None:
                    return task_id
                frames_count += 1

                if use_timeout and frames_count >= max_frames:
                    break

            if use_timeout:
                attempts += 1
                if attempts >= max_attempts:

                    print("TimeoutError")
                    return 1

    def get_code(self, duration_frames=15, mode='color'):
        """
        检测颜色或字母，要求在连续帧内保持不变才算稳定。

        :param duration_frames: 连续多少帧保持一致视为稳定
        :param mode: 检测模式，支持 'color' 或 'letter'
        :return: 稳定检测到的代码
        """
        max_total_frames = 30

        last_code = None
        stable_count = 0
        total_frames = 0

        while total_frames < max_total_frames:
            (self.grabbed, self.frame) = self.stream.read()
            total_frames += 1

            if mode == 'color':
                code = Vision.detect_color(self.frame)
            elif mode == 'letter':
                code = Vision.recognize_letter(self.frame)

            if code == last_code and code != 0:
                stable_count += 1
                if stable_count >= duration_frames:

                    print(f"Detected Stable ({mode}): {code}")
                    return code
            else:
                stable_count = 1  # 当前帧视为第 1 帧
                last_code = code


        print("detect time out")
        return -1

    def get_valid_code(self, duration_frames=10, mode='color'):
        """
        持续检测直到获取有效代码（code != 0）
        """
        max_attempts = 5

        attempts = 0

        print("getting color")
        while attempts < max_attempts:
            code = self.get_code(duration_frames, mode)
            if code != 0:
                return code
            attempts +=1

        return -1

    def get_circle_center(self, target_detect_count=20, min_r=75, max_r=95, target_center=(170, 305)):
        circle_centers_list = []
        detected_frames = 0

        while detected_frames < target_detect_count:
            (self.grabbed, self.frame) = self.stream.read()
            circle_centers = Vision.detect_circles(self.frame, min_r, max_r, tuple(reversed(target_center)))

            # 帧数统计
            if circle_centers:
                circle_centers_list.extend(circle_centers)
                detected_frames += 1

        if circle_centers_list:
            y_vals = [center[0] for center in circle_centers_list]
            x_vals = [center[1] for center in circle_centers_list]

            # 计算众数
            mode_x = Counter(x_vals).most_common(1)[0][0]
            mode_y = Counter(y_vals).most_common(1)[0][0]


            print(mode_x,mode_y)

            dx = mode_x - target_center[0]
            dy = mode_y - target_center[1]

            return (dx, dy)
        else:
            return (0, 0)
