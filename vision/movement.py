# vision/movement.py — 高层导航与任务调度模块

import time
from config import (
    SPEED_FAST, SPEED_NORMAL, SPEED_SLOW,
    ACC_FAST, ACC_NORMAL, ACC_SLOW,
    FIELD_WIDTH, FIELD_HEIGHT,
    CYLINDER_POSITIONS, BLOCK_POSITIONS,
    BLOCK_TO_PODIUM, PODIUM_HEIGHTS,
)


class MovementController:
    """高层运动控制 — 组合 STM32 底层任务为逻辑动作"""

    def __init__(self, stm32):
        self.stm32 = stm32
        self.current_x = 0.0
        self.current_y = 0.0
        self.current_yaw = 0.0

    def init_position(self):
        """初始化位置为HOME原点"""
        self.current_x = 0.0
        self.current_y = 0.0
        self.current_yaw = 0.0
        self.stm32.set_speed(SPEED_FAST, ACC_FAST)

    def goto(self, x_mm, y_mm, use_fine=False):
        """
        移动到世界坐标 (mm)。
        返回: 是否成功
        """
        if use_fine:
            result = self.stm32.fine_move(x_mm, y_mm)
        else:
            result = self.stm32.move_to(x_mm, y_mm)

        if result:
            self.current_x = x_mm
            self.current_y = y_mm
            return True
        return False

    def goto_relative(self, dx_mm, dy_mm):
        """相对移动 (mm) — 使用精细移动"""
        result = self.stm32.fine_move(dx_mm, dy_mm)
        if result:
            self.current_x += dx_mm
            self.current_y += dy_mm
            return True
        return False

    def turn_to(self, angle_deg):
        """转向到绝对角度 (度)"""
        turn_angle = angle_deg - self.current_yaw
        # 归一化到 [-180, 180]
        while turn_angle > 180:
            turn_angle -= 360
        while turn_angle < -180:
            turn_angle += 360

        result = self.stm32.turn(int(turn_angle))
        if result:
            self.current_yaw = angle_deg
            return True
        return False

    def calibrate_yaw(self):
        """IMU角度回正"""
        result = self.stm32.calibrate_angle()
        if result:
            self.current_yaw = 0.0
        return result

    def approach_object(self, obj_world_x, obj_world_y, offset_mm=120):
        """
        接近物体: 先快速移动到物体前方offset处，再精细逼近。
        offset_mm: 停在物体前方的距离 (mm)
        """
        # 计算方向角
        dx = obj_world_x - self.current_x
        dy = obj_world_y - self.current_y
        angle_to_obj = 0
        if dy != 0:
            import math
            angle_to_obj = math.atan2(dx, dy) * 180 / math.pi

        # 计算前置点
        import math
        angle_rad = math.atan2(dx, dy)
        pre_x = obj_world_x - offset_mm * math.sin(angle_rad)
        pre_y = obj_world_y - offset_mm * math.cos(angle_rad)

        print(f"[Move] 接近目标 ({obj_world_x}, {obj_world_y}) "
              f"→ 前置点 ({pre_x:.0f}, {pre_y:.0f})")

        # 快速移动到前置点
        if not self.goto(int(pre_x), int(pre_y)):
            return False

        # 转向面对物体
        self.turn_to(angle_to_obj)

        return True

    def pick_cylinder(self, direction=1):
        """取一个圆柱体 (Task 1)"""
        return self.stm32.pickup_sequence(direction, obj_type=0)

    def pick_block(self, direction=1):
        """取一个方块 (Task 2)"""
        return self.stm32.pickup_sequence(direction, obj_type=1)

    def place_at_podium(self, direction, podium_level):
        """
        放置到颁奖台。
        podium_level: 0=季军(地面), 1=亚军(18mm), 2=冠军(36mm)
        """
        return self.stm32.place_sequence(direction, podium_level)

    def place_at_ring(self, direction):
        """放置到地面目标环 (Task 1)"""
        return self.stm32.place_sequence(direction, target=0)

    def return_home(self):
        """返回HOME区域"""
        print("[Move] 返回HOME...")
        self.stm32.set_speed(SPEED_FAST, ACC_FAST)
        success = self.goto(0, 0)
        if success:
            # 确保停在HOME内
            self.stm32.fine_move(0, 0)
        return success

    def scan_qr_code(self):
        """
        QR码扫描姿态: 摄像头伸出，滑轨到摄像头位置。
        调用后等待视觉端检测QR码。
        """
        self.stm32.camera_servo(1)  # 伸出摄像头
        self.stm32.slider(3)         # 滑轨到摄像头位置

    def reset_arm(self):
        """机械臂复位: 滑轨回最高，摄像头收回"""
        self.stm32.slider(6)         # 滑轨到最上
        self.stm32.camera_servo(0)   # 摄像头收回
