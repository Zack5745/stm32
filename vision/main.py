# vision/main.py — 比赛主调度程序 (追加标定模式)
# ... (前面内容保持不变, 仅追加 calibrate 入口)

import sys
import time
import threading
import traceback

from camera import Camera, CameraStream
from stm32_comm import STM32Comm
from qr_detector import QRDetector
from color_detector import ColorDetector
from coordinate import CoordinateTransformer
from movement import MovementController
from config import (
    CYLINDER_POSITIONS, BLOCK_POSITIONS,
    BLOCK_TO_PODIUM, TASK1_COLORS,
    MATERIAL_LEFT_CENTER, MATERIAL_RIGHT_CENTER,
    TARGET_RINGS_CENTER, PODIUM_AREA,
    SPEED_NORMAL, ACC_NORMAL,
)


class CompetitionScheduler:
    """比赛主调度器"""

    STATE_INIT = "INIT"
    STATE_SCAN_QR1 = "SCAN_QR1"
    STATE_TASK1_PICK = "TASK1_PICK"
    STATE_TASK1_PLACE = "TASK1_PLACE"
    STATE_SCAN_QR2 = "SCAN_QR2"
    STATE_TASK2_PICK = "TASK2_PICK"
    STATE_TASK2_PLACE = "TASK2_PLACE"
    STATE_RETURN_HOME = "RETURN_HOME"
    STATE_DONE = "DONE"
    STATE_ERROR = "ERROR"

    def __init__(self):
        self.camera = Camera()
        self.stream = None
        self.stm32 = STM32Comm()
        self.qr_detector = QRDetector()
        self.color_detector = ColorDetector()
        self.coord = CoordinateTransformer()
        self.mover = None

        self.task1_colors = None
        self.task2_blocks = None

        self.state = self.STATE_INIT
        self.running = False
        self.start_time = 0

        self.task1_picked = []
        self.task2_picked = []
        self.current_task1_idx = 0
        self.current_task2_idx = 0

    def init(self):
        """初始化所有模块"""
        print("\n" + "=" * 50)
        print("  智能车竞赛 — 视觉系统启动")
        print("=" * 50)

        if not self.camera.open():
            print("❌ 摄像头初始化失败")
            return False

        self.stream = CameraStream(self.camera)
        self.stream.start()

        try:
            self.stm32.open()
        except Exception as e:
            print(f"❌ STM32通信初始化失败: {e}")
            return False

        self.mover = MovementController(self.stm32)
        self.mover.init_position()
        self.mover.reset_arm()

        print("✅ 系统初始化完成\n")
        return True

    def run(self):
        """运行比赛主循环"""
        if not self.init():
            self.state = self.STATE_ERROR
            return

        self.running = True
        self.start_time = time.time()

        try:
            # ===== 阶段1: 扫描任务1 QR码 =====
            self.state = self.STATE_SCAN_QR1
            if not self._scan_qr(1):
                return
            print(f"📋 任务1 颜色顺序: {self.task1_colors}")

            # ===== 阶段2: 任务1 — 搬运5个圆柱 =====
            self.state = self.STATE_TASK1_PICK
            for i, color in enumerate(self.task1_colors):
                if not self.running:
                    break
                print(f"\n--- 任务1: 取 {color} 圆柱 ({i+1}/5) ---")
                success = self._pick_cylinder(color, i)
                if not success:
                    print(f"⚠ 取 {color} 失败，跳过")
                self.task1_picked.append(color)

            self.state = self.STATE_TASK1_PLACE
            for i, color in enumerate(self.task1_colors):
                if not self.running:
                    break
                print(f"\n--- 任务1: 放 {color} 圆柱到目标环 ({i+1}/5) ---")
                success = self._place_cylinder(i + 1)
                if not success:
                    print(f"⚠ 放 {color} 失败，跳过")

            # ===== 阶段3: 扫描任务2 QR码 =====
            self.state = self.STATE_SCAN_QR2
            if not self._scan_qr(2):
                return
            print(f"📋 任务2 方块顺序: {self.task2_blocks}")

            # ===== 阶段4: 任务2 — 搬运3个方块 =====
            self.state = self.STATE_TASK2_PICK
            for i, label in enumerate(self.task2_blocks):
                if not self.running:
                    break
                print(f"\n--- 任务2: 取 {label} 方块 ({i+1}/3) ---")
                success = self._pick_block(label, i)
                if not success:
                    print(f"⚠ 取 {label} 失败，跳过")
                self.task2_picked.append(label)

            self.state = self.STATE_TASK2_PLACE
            for i, label in enumerate(self.task2_blocks):
                if not self.running:
                    break
                podium = BLOCK_TO_PODIUM.get(label, 0)
                podium_names = {0: "地面(季军)", 1: "亚军台", 2: "冠军台"}
                print(f"\n--- 任务2: 放 {label} 方块到"
                      f" {podium_names.get(podium, '?')} ({i+1}/3) ---")
                success = self._place_block(i + 1, podium)
                if not success:
                    print(f"⚠ 放 {label} 失败，跳过")

            # ===== 阶段5: 返回HOME =====
            self.state = self.STATE_RETURN_HOME
            self.mover.return_home()

            elapsed = time.time() - self.start_time
            print(f"\n✅ 比赛完成! 用时: {elapsed:.1f}s")

        except KeyboardInterrupt:
            print("\n⚠ 用户中断")
        except Exception as e:
            print(f"\n❌ 比赛异常: {e}")
            traceback.print_exc()
        finally:
            self.state = self.STATE_DONE
            self.shutdown()

    def shutdown(self):
        """关闭所有模块"""
        self.running = False
        if self.stream:
            self.stream.stop()
        self.camera.close()
        self.stm32.close()
        print("[Main] 系统已关闭")

    def _scan_qr(self, task_type):
        print(f"\n🔍 扫描任务{task_type} QR码...")
        self.mover.scan_qr_code()
        time.sleep(1)

        max_attempts = 30
        for attempt in range(max_attempts):
            frame = self.stream.read()
            if frame is None:
                time.sleep(0.1)
                continue

            qr_num, seq = self.qr_detector.read_task_sequence(frame, task_type)
            if qr_num is not None and seq is not None:
                if task_type == 1:
                    self.task1_colors = seq
                else:
                    self.task2_blocks = seq
                print(f"  ✅ 扫到QR #{qr_num}: {seq}")
                self.mover.reset_arm()
                return True

            if attempt % 10 == 0:
                print(f"  ... 尝试第{attempt+1}次")
            time.sleep(0.2)

        print(f"❌ 未能扫描到任务{task_type} QR码")
        return False

    def _find_color_object(self, target_color):
        frame = self.stream.read()
        if frame is None:
            return None
        objects = self.color_detector.detect_color(frame, target_color)
        if not objects:
            return None
        best = max(objects, key=lambda o: o["area"])
        return self.coord.pixel_to_world(best["center"][0], best["center"][1])

    def _find_block_object(self, target_label):
        frame = self.stream.read()
        if frame is None:
            return None
        blocks = self.color_detector.detect_block_labels(frame)
        for block in blocks:
            if block["label"] == target_label:
                return self.coord.pixel_to_world(block["center"][0],
                                                  block["center"][1])
        return None

    def _pick_cylinder(self, color, index):
        base_x, base_y = MATERIAL_LEFT_CENTER
        offset_x, offset_y = CYLINDER_POSITIONS[index]
        target_x = base_x + offset_x
        target_y = base_y + offset_y

        self.mover.approach_object(target_x, target_y, offset_mm=150)

        world_pos = self._find_color_object(color)
        if world_pos:
            dx = world_pos[0] - self.mover.current_x
            dy = world_pos[1] - self.mover.current_y
            self.mover.goto_relative(int(dx), int(dy))

        return self.mover.pick_cylinder(direction=index + 1)

    def _place_cylinder(self, direction):
        ring_x, ring_y = TARGET_RINGS_CENTER
        self.mover.approach_object(ring_x, ring_y, offset_mm=200)
        time.sleep(0.5)
        return self.mover.place_at_ring(direction)

    def _pick_block(self, label, index):
        base_x, base_y = MATERIAL_RIGHT_CENTER
        offset_x, offset_y = BLOCK_POSITIONS[index]
        target_x = base_x + offset_x
        target_y = base_y + offset_y

        self.mover.approach_object(target_x, target_y, offset_mm=150)

        world_pos = self._find_block_object(label)
        if world_pos:
            dx = world_pos[0] - self.mover.current_x
            dy = world_pos[1] - self.mover.current_y
            self.mover.goto_relative(int(dx), int(dy))

        return self.mover.pick_block(direction=index + 1)

    def _place_block(self, direction, podium_level):
        podium_x, podium_y = PODIUM_AREA
        self.mover.approach_object(podium_x, podium_y, offset_mm=200)
        time.sleep(0.5)
        return self.mover.place_at_podium(direction, podium_level)


# ===== 调试模式 =====

def test_camera():
    cam = Camera()
    if cam.open():
        for _ in range(10):
            frame = cam.read()
            if frame is not None:
                print(f"  帧尺寸: {frame.shape}")
        cam.close()

def test_qr_detection():
    cam = Camera()
    qr = QRDetector()
    if cam.open():
        for attempt in range(20):
            frame = cam.read()
            if frame is None:
                time.sleep(0.1)
                continue
            results = qr.detect(frame)
            if results:
                for r in results:
                    print(f"  QR数据: {r['data']} 位置: {r['center']}")
            debug = qr.draw_debug(frame, results)
            cv2.imwrite(f"/tmp/qr_debug_{attempt}.jpg", debug)
            time.sleep(0.5)
        cam.close()

def test_color_detection():
    cam = Camera()
    detector = ColorDetector()
    if cam.open():
        for attempt in range(20):
            frame = cam.read()
            if frame is None:
                time.sleep(0.1)
                continue
            all_colors = detector.detect_all_colors(frame)
            for color, objects in all_colors.items():
                print(f"  {color}: {len(objects)} 个")
            debug = detector.draw_debug(frame, all_colors)
            cv2.imwrite(f"/tmp/color_debug_{attempt}.jpg", debug)
            time.sleep(0.5)
        cam.close()

def run_calibration():
    """运行相机标定流程"""
    from camera import Camera
    cam = Camera(enable_calib=False)
    if cam.open():
        cam.run_calibration()
        cam.close()


if __name__ == "__main__":
    import argparse
    import cv2

    parser = argparse.ArgumentParser(description="智能车竞赛视觉系统")
    parser.add_argument("--mode",
                        choices=["run", "calibrate", "test_cam",
                                 "test_qr", "test_color"],
                        default="run", help="运行模式")
    args = parser.parse_args()

    if args.mode == "run":
        scheduler = CompetitionScheduler()
        scheduler.run()
    elif args.mode == "calibrate":
        run_calibration()
    elif args.mode == "test_cam":
        test_camera()
    elif args.mode == "test_qr":
        test_qr_detection()
    elif args.mode == "test_color":
        test_color_detection()
    else:
        print(f"未知模式: {args.mode}")
