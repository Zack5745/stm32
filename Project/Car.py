import Uart
import time
import Camera
import math
import datetime

# 任务1与任务2目标区映射字典

task1_place_dict = [
    {'a': 4, 'b': 5, 'c': 1, 'd': 2, 'e': 3},
    {'a': 5, 'b': 4, 'c': 1, 'd': 2, 'e': 3},
    {'a': 5, 'b': 4, 'c': 2, 'd': 1, 'e': 3},
    {'a': 3, 'b': 5, 'c': 4, 'd': 1, 'e': 2},
    {'a': 5, 'b': 1, 'c': 3, 'd': 4, 'e': 2},
    {'a': 4, 'b': 1, 'c': 3, 'd': 5, 'e': 2},
    {'a': 3, 'b': 2, 'c': 4, 'd': 5, 'e': 1},
    {'a': 2, 'b': 5, 'c': 3, 'd': 4, 'e': 1},
    {'a': 5, 'b': 2, 'c': 4, 'd': 3, 'e': 1},
    {'a': 4, 'b': 1, 'c': 3, 'd': 2, 'e': 5},
    {'a': 1, 'b': 3, 'c': 2, 'd': 4, 'e': 5},
    {'a': 2, 'b': 1, 'c': 4, 'd': 3, 'e': 5},
    {'a': 5, 'b': 1, 'c': 3, 'd': 2, 'e': 4},
    {'a': 1, 'b': 2, 'c': 5, 'd': 3, 'e': 4},
    {'a': 3, 'b': 5, 'c': 2, 'd': 1, 'e': 4},
    {'a': 2, 'b': 3, 'c': 1, 'd': 5, 'e': 4},
]

task2_fetch_dict = [
    {1: 1, 2: 2, 3: 3},
    {1: 1, 2: 3, 3: 2},
    {1: 2, 2: 1, 3: 3},
    {1: 2, 2: 3, 3: 1},
    {1: 3, 2: 1, 3: 2},
    {1: 3, 2: 2, 3: 1},
]

class Car:

    def __init__(self, com: str,
                 camera_f="/dev/v4l/by-path/????A-video-index0",
                 camera_g="/dev/v4l/by-path/????B-video-index0"):
        """
        ???Car
        :param com: ??????, /dev/ttyUSB0 ? /dev/ttyAMA0
        :param camera_f: ??????, ?????? ls /dev/v4l/by-path/ ??
        :param camera_g: ??????, ??
        """
        self.uart = Uart.Uart(com)
        self.cameraF = Camera.Camera(camera_f)
        self.cameraG = Camera.Camera(camera_g)
        self.task1_candidates = [1, 2, 3, 4, 5]
        self.task2_candidates = [1, 2, 3]
        self.task1_unknown_disc = []
        self.task1_upload_dict = {}
        self.task2_upload_dict = {}
        self.task1 = 0
        self.task2 = 0

    def __del__(self):
        """
        析构函数，关闭串口
        """
        self.uart.close()

    def log_step(self, msg: str):
        """
        打印统一格式的步骤日志
        """
        now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")

        print(f"\033[33m[{now}] {msg}\033[0m")

    def process_unknown_color(self):
        self.log_step("process_unknown_color")
        if not self.task1_unknown_disc:
            return

        self.task1_upload_dict.update(dict(zip(self.task1_candidates, self.task1_unknown_disc)))

    def move_and_calibrate(self, dx=0, dy=0, unit="cm", use_cal=True):
        """
        统一封装移动指令，执行完后自动校准
        :param dx: X方向偏移
        :param dy: Y方向偏移
        :param unit: 单位，"cm"或"mm"
        """
        if dx != 0 or dy != 0:
            if unit == "cm":
                self.uart.car_move_xy_cm(dx, dy)
            elif unit == "mm":
                self.uart.car_move_xy_mm(dx, dy)
            if use_cal:
                self.uart.car_move_calibration()

    def car_ready(self):
        self.uart.uart.flushOutput()
        self.uart.car_ready()

    def move_with_correct(self, target_center = (155, 305), min_r=75, max_r=90, detect_count=20):
        """
        根据视觉中心修正坐标，自动完成一次或两次修正
        """
        # target_center = (155, 305) if mode=="ground" else (160, 304)

        print(f"center={target_center}")
        dx, dy = self.cameraG.get_circle_center(detect_count, min_r, max_r, target_center)
        mx, my = round(2.7 * dx), round(-2.7 * dy)
        self.move_and_calibrate(mx, my, unit="mm", use_cal=False)
        if abs(mx) > 200 or abs(my) > 200:
            dx2, dy2 = self.cameraG.get_circle_center(detect_count, min_r, max_r, target_center)
            mx2, my2 = round(2.7 * dx2), round(-2.7 * dy2)
            self.move_and_calibrate(mx2, my2, unit="mm", use_cal=False)

    # --- 抓取动作组 ---
    def fetch_task_color(self, place_id):
        frames = 5
        candidates = self.task1_candidates

        self.uart.arm_move_height("place_ground")
        color_id = self.cameraG.get_valid_code(frames, mode="color")
        disc_id = place_id

        if color_id !=0 and color_id in candidates:
            candidates.remove(color_id)
            self.task1_upload_dict[color_id] = disc_id
        else:
            self.task1_unknown_disc.append(disc_id)

        self.uart.arm_upload(disc_id, "low", wait=False)
        self.uart.wait_for_32_ack(10, 85)

    def fetch_task_letter(self, place_id, disc_id):
        candidates = self.task2_candidates

        fetch_id = task2_fetch_dict[self.task2][place_id]
        self.task2_upload_dict[fetch_id] = disc_id

        self.uart.arm_upload(disc_id, "high", wait=False)
        self.uart.wait_for_32_ack(10, 85)

    # --- 放置动作组 ---
    def place_disc(self, disc_id, height = "low"):
        # mode = "second" if height=="low" else "ground"
        target_center = (160, 304) if height == "low" else (155, 305)
        self.move_with_correct(target_center)
        self.uart.arm_download(disc_id, height, wait=False)
        self.uart.wait_for_32_ack(10, 96)

    # --- 移动到二维码附近的固定位置 ---
    def move_to_qr_position_task1(self):
        self.log_step("move to qr position task1")
        self.move_and_calibrate(dx=-30)
        self.move_and_calibrate(dy=57)

    def move_to_qr_position_task2(self):
        self.log_step("move to qr position task2")
        self.move_and_calibrate(dy=-14)
        self.uart.car_move_angle(-180)
        self.move_and_calibrate(dx=46)

    # --- 扫码获取任务编号 ---
    def scan_qr_task1(self):
        self.move_to_qr_position_task1()
        self.log_step("scan qr task1")
        self.task1 = self.cameraF.qr_scan(use_timeout=True) - 1

        print(self.task1)

    def scan_qr_task2(self):
        self.uart.arm_move_height(height="second", wait=False)
        self.move_to_qr_position_task2()
        self.log_step("scan qr task2")
        self.task2 = self.cameraF.qr_scan(use_timeout=True) - 1

        print(self.task2)

    # --- 抓取任务 ---
    def fetch_task1_item1(self):
        self.log_step("fetch task1 - fetch item 1")
        self.move_and_calibrate(dx=-8)
        self.move_and_calibrate(dy=49)
        self.move_with_correct(target_center=(155, 295), max_r=100)
        self.fetch_task_color(1)

    def fetch_task1_item2(self):
        self.log_step("fetch task1 - fetch item 2")
        self.uart.car_move_angle(-180)
        self.move_and_calibrate(dx=3, dy=-34)
        self.move_with_correct(target_center=(155, 295), max_r=100)
        self.fetch_task_color(2)

    def fetch_task1_item3(self):
        self.log_step("fetch task1 - fetch item 3")
        self.move_and_calibrate(dx=47, dy=-13)
        self.move_with_correct(target_center=(155, 295), max_r=100)
        self.fetch_task_color(3)

    def fetch_task1_item4(self):
        self.log_step("fetch task1 - fetch item 4")
        self.move_and_calibrate(dx=47, dy=13)
        self.move_with_correct(target_center=(155, 295), max_r=100)
        self.fetch_task_color(4)

    def fetch_task1_item5(self):
        self.log_step("fetch task1 - fetch item 5")
        self.move_and_calibrate(dx=34, dy=34)
        self.move_with_correct(target_center=(155, 295), max_r=100)
        self.fetch_task_color(5)

    # --- 抓取任务2 ---
    def fetch_task2_item3(self):
        self.log_step("fetch task2 - fetch item 3")
        self.uart.car_move_angle(-180)
        self.move_and_calibrate(dx=8, dy=76)
        self.uart.arm_move_height("second", wait=True)
        self.move_with_correct()
        self.fetch_task_letter(3, 3)

    def fetch_task2_item2(self):
        self.log_step("fetch task2 - fetch item 2")
        self.move_and_calibrate(dx=42, dy=10)
        self.uart.arm_move_height("second", wait=True)
        self.move_with_correct()
        self.fetch_task_letter(2, 4)

    def fetch_task2_item1(self):
        self.log_step("fetch task2 - fetch item 1")
        self.move_and_calibrate(dx=42, dy=-10)
        self.uart.arm_move_height("second", wait=True)
        self.move_with_correct()
        self.fetch_task_letter(1, 1)

    # --- 放置任务1 ---
    def place_task1_place_a(self):
        self.log_step("place task1 place a")
        self.move_and_calibrate(dx=-66, dy=42)
        self.uart.arm_move_height("second", True)
        color_id = task1_place_dict[self.task1]['a']
        disc_id = self.task1_upload_dict[color_id]
        self.place_disc(disc_id)

    def place_task1_place_b(self):
        self.log_step("place task1 place b")
        self.move_and_calibrate(dx=-27, dy=20)
        self.uart.arm_move_height("second", True)
        color_id = task1_place_dict[self.task1]['b']
        disc_id = self.task1_upload_dict[color_id]
        self.place_disc(disc_id)

    def place_task1_place_c(self):
        self.log_step("place task1 place c")
        self.move_and_calibrate(dy=30)
        self.move_and_calibrate(dx=29, dy=35)
        self.uart.arm_move_height("second", True)
        color_id = task1_place_dict[self.task1]['c']
        disc_id = self.task1_upload_dict[color_id]
        self.place_disc(disc_id)

    def place_task1_place_d(self):
        self.log_step("place task1 place d")
        self.move_and_calibrate(dx=-28, dy=12)
        self.uart.arm_move_height("second", True)
        color_id = task1_place_dict[self.task1]['d']
        disc_id = self.task1_upload_dict[color_id]
        self.place_disc(disc_id)

    def place_task1_place_e(self):
        self.log_step("place task1 place e")
        self.move_and_calibrate(dx=8, dy=50)
        self.uart.arm_move_height("second", True)
        color_id = task1_place_dict[self.task1]['e']
        disc_id = self.task1_upload_dict[color_id]
        self.place_disc(disc_id)

    # --- 放置任务2 ---
    def place_task2_place_1st(self):
        self.log_step("place task2 place 1st")
        self.uart.arm_move_height("first", False)
        self.move_and_calibrate(dy=-27)
        disc_id = self.task2_upload_dict[1]
        self.place_disc(disc_id, "first")

    def place_task2_place_2nd(self):
        self.log_step("place task2 place 2nd")
        self.move_and_calibrate(dx=50)
        self.uart.arm_move_stretch("out", False)
        self.uart.arm_move_height("second", False)
        self.move_and_calibrate(dy=-120)
        disc_id = self.task2_upload_dict[2]
        self.place_disc(disc_id, "second")

    def place_task2_place_3rd(self):
        self.log_step("place task2 place 3rd")
        self.uart.arm_move_height("ground", False)
        self.move_and_calibrate(dy=-27)
        disc_id = self.task2_upload_dict[3]
        self.place_disc(disc_id, "ground")

    # --- 返回起点 ---
    def back_to_home(self):
        self.log_step("back to home")
        self.uart.arm_move_stretch("in", False)
        self.move_and_calibrate(dx=-15)
        self.move_and_calibrate(dy=27)
        self.uart.car_move_angle(-90)
        self.move_and_calibrate(dy=174)
        self.uart.arm_move_angle("in")
        self.log_step("ALL DONE")


if __name__ == "__main__":
    car = Car(com='/dev/ttyUSB0')
