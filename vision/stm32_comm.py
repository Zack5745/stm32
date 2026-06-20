# vision/stm32_comm.py — STM32 UART通信模块
# 协议格式: @XX!±YYY|±ZZZ#
#   @ = 帧头, ! = 分隔符1, | = 分隔符2, # = 帧尾
#   XX = 2位任务编号 (01-10)
#   ±YYY = 带符号4字符值 (符号+3位数字)
#   ±ZZZ = 带符号4字符值

import serial
import time
import threading
from config import (
    UART_DEVICE, UART_BAUD, UART_TIMEOUT,
    UART_RESPONSE_TIMEOUT,
    TASK_MOVE, TASK_TURN, TASK_SLIDER, TASK_SLIDER_TURN,
    TASK_PICK, TASK_PLACE, TASK_CALIBRATE, TASK_CAMERA_SERVO,
    TASK_FINE_MOVE, TASK_SET_SPEED,
)


class STM32Comm:
    """STM32 UART通信管理"""

    def __init__(self, device=UART_DEVICE, baud=UART_BAUD):
        self.device = device
        self.baud = baud
        self.ser = None
        self.lock = threading.Lock()
        self.last_response = None
        self.response_event = threading.Event()
        self._reader_thread = None
        self._running = False

    def open(self):
        """打开串口"""
        self.ser = serial.Serial(
            port=self.device,
            baudrate=self.baud,
            timeout=UART_TIMEOUT,
            bytesize=serial.EIGHTBITS,
            parity=serial.PARITY_NONE,
            stopbits=serial.STOPBITS_ONE,
        )
        self._running = True
        self._reader_thread = threading.Thread(target=self._read_loop, daemon=True)
        self._reader_thread.start()
        print(f"[STM32Comm] 已连接 {self.device} @ {self.baud}")

    def close(self):
        """关闭串口"""
        self._running = False
        if self._reader_thread:
            self._reader_thread.join(timeout=1.0)
        if self.ser and self.ser.is_open:
            self.ser.close()
            print("[STM32Comm] 串口已关闭")

    def _read_loop(self):
        """后台读取线程 — 持续监听STM32回复"""
        buf = b""
        while self._running:
            try:
                if self.ser and self.ser.is_open and self.ser.in_waiting > 0:
                    data = self.ser.read(self.ser.in_waiting)
                    buf += data
                    # STM32回复是纯数字字符串如 "01", "05", "85", "95", "96"
                    # 每条回复固定2字节
                    while len(buf) >= 2:
                        candidate = buf[:2]
                        if candidate.isdigit():
                            resp = candidate.decode("ascii")
                            self.last_response = resp
                            self.response_event.set()
                            buf = buf[2:]
                        else:
                            # 跳过非数字字节
                            buf = buf[1:]
                else:
                    time.sleep(0.01)
            except Exception as e:
                print(f"[STM32Comm] 读取异常: {e}")
                time.sleep(0.1)

    def _build_frame(self, task_num, data1, data2):
        """构建协议帧 @XX!±YYY|±ZZZ#"""
        sign1 = "+" if data1 >= 0 else "-"
        sign2 = "+" if data2 >= 0 else "-"
        val1 = abs(data1)
        val2 = abs(data2)
        return f"@{task_num:02d}!{sign1}{val1:03d}|{sign2}{val2:03d}#"

    def send_command(self, task_num, data1=0, data2=0):
        """
        发送命令到STM32，阻塞等待完成回复。
        返回: 回复字符串 (如 "01","05","85","95")
        """
        with self.lock:
            frame = self._build_frame(task_num, data1, data2)
            self.response_event.clear()
            self.last_response = None

            # 发送
            self.ser.write(frame.encode("ascii"))
            self.ser.flush()
            print(f"[STM32] → {frame}")

            # 等待回复
            if not self.response_event.wait(timeout=UART_RESPONSE_TIMEOUT):
                print(f"[STM32] ⚠ 任务{task_num:02d} 超时未收到回复")
                return None

            resp = self.last_response
            print(f"[STM32] ← {resp}")
            return resp

    def send_command_nonblock(self, task_num, data1=0, data2=0):
        """
        非阻塞发送命令 (不等待回复)。
        用于需要持续轮询状态的任务 (如任务5取物、任务6放置)。
        """
        with self.lock:
            frame = self._build_frame(task_num, data1, data2)
            self.response_event.clear()
            self.last_response = None
            self.ser.write(frame.encode("ascii"))
            self.ser.flush()
            print(f"[STM32] → {frame} (nonblock)")

    def wait_response(self, timeout=None):
        """等待任意回复"""
        if timeout is None:
            timeout = UART_RESPONSE_TIMEOUT
        if self.response_event.wait(timeout=timeout):
            return self.last_response
        return None

    def wait_for_complete(self, expected_task_num, timeout=None):
        """
        等待任务完成回复 (如期望"05"则忽略"85"/"95"中间状态)。
        用于任务5/6这类有多阶段状态回复的操作。
        """
        if timeout is None:
            timeout = UART_RESPONSE_TIMEOUT
        expected = f"{expected_task_num:02d}"
        start = time.time()

        while time.time() - start < timeout:
            resp = self.wait_response(timeout=0.5)
            if resp is None:
                continue
            if resp == expected:
                print(f"[STM32] 任务{expected} 完成")
                return resp
            else:
                print(f"[STM32] 状态更新: {resp}")
        print(f"[STM32] ⚠ 任务{expected} 等待完成超时")
        return None

    # ---- 高层封装 ----
    def move_to(self, x_mm, y_mm, timeout=None):
        """任务1: 移动到指定坐标 (mm)"""
        return self.send_command(TASK_MOVE, x_mm, y_mm)

    def turn(self, angle_deg, timeout=None):
        """任务2: 旋转指定角度 (度)"""
        return self.send_command(TASK_TURN, angle_deg, 0)

    def slider(self, position, timeout=None):
        """任务3: 滑轨上下移动 (0-6)"""
        return self.send_command(TASK_SLIDER, position, 0)

    def slider_turn(self, direction, timeout=None):
        """任务4: 滑轨内外旋转 (0=IN, 1=OUT)"""
        return self.send_command(TASK_SLIDER_TURN, direction, 0)

    def pick_object(self, direction, obj_from):
        """
        任务5: 取物料 (阻塞等待完成)
        direction: 1-5 (放入小车的位置)
        obj_from: 0=圆柱, 1=方块
        返回: "05"=成功, None=超时
        """
        self.send_command_nonblock(TASK_PICK, direction, obj_from)
        return self.wait_for_complete(TASK_PICK)

    def place_object(self, direction, target):
        """
        任务6: 放物料 (阻塞等待完成)
        direction: 1-5
        target: 0=地面, 1=亚军, 2=冠军, 3=季军
        返回: "06"=成功, None=超时
        """
        self.send_command_nonblock(TASK_PLACE, direction, target)
        return self.wait_for_complete(TASK_PLACE)

    def calibrate_angle(self):
        """任务7: 角度回正"""
        return self.send_command(TASK_CALIBRATE, 0, 0)

    def camera_servo(self, position):
        """任务8: 摄像头舵机 (0=收, 1=伸)"""
        return self.send_command(TASK_CAMERA_SERVO, position, 0)

    def fine_move(self, dx_mm, dy_mm):
        """任务9: 精细移动 (mm, 慢速高精度)"""
        return self.send_command(TASK_FINE_MOVE, dx_mm, dy_mm)

    def set_speed(self, speed, acceleration):
        """任务10: 设置速度"""
        return self.send_command(TASK_SET_SPEED, speed, acceleration)

    # ---- 组合动作 ----
    def pickup_sequence(self, direction, obj_type=0):
        """
        完整取物序列: 伸摄像头→滑轨到取物位→抓取→滑轨上升→收摄像头
        obj_type: 0=圆柱, 1=方块
        """
        steps = [
            ("摄像头伸出", self.camera_servo, (1,)),
            ("滑轨到取物位", self.slider, (0,)),
            ("执行取物", self.pick_object, (direction, obj_type)),
            ("滑轨上升", self.slider, (6,)),
            ("摄像头收回", self.camera_servo, (0,)),
        ]
        for desc, func, args in steps:
            print(f"  └─ {desc}")
            result = func(*args)
            if result is None and func != self.camera_servo:
                print(f"  ⚠ {desc} 失败")
                return False
        return True

    def place_sequence(self, direction, target):
        """
        完整放物序列: 伸摄像头→滑轨到对应高度→放置→滑轨上升→收摄像头
        target: 0=地面 1=亚军 2=冠军 3=季军
        """
        # target对应滑轨位置: 0→0(取物高度/地面), 1→1(亚军), 2→2(冠军)
        slider_pos_map = {0: 0, 1: 1, 2: 2, 3: 0}
        slider_pos = slider_pos_map.get(target, 0)

        steps = [
            ("摄像头伸出", self.camera_servo, (1,)),
            ("滑轨到目标高度", self.slider, (slider_pos,)),
            ("执行放置", self.place_object, (direction, target)),
            ("滑轨上升", self.slider, (6,)),
            ("摄像头收回", self.camera_servo, (0,)),
        ]
        for desc, func, args in steps:
            print(f"  └─ {desc}")
            result = func(*args)
            if result is None and func != self.camera_servo:
                print(f"  ⚠ {desc} 失败")
                return False
        return True
