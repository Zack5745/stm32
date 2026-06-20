# vision/qr_detector.py — QR二维码检测与解析模块
# 16个QR码 (50mm×50mm), 编号1-16

import cv2
import numpy as np
from config import QR_TASK1_MAP, QR_TASK2_MAP, TASK1_COLORS


class QRDetector:
    """QR码检测器 — 使用 pyzbar 或 OpenCV 内置检测器"""

    def __init__(self):
        self._detector = None
        self._use_pyzbar = False
        self._init_detector()

    def _init_detector(self):
        """初始化检测器"""
        # 优先使用 pyzbar
        try:
            from pyzbar.pyzbar import decode
            self._decode = decode
            self._use_pyzbar = True
            print("[QRDetector] 使用 pyzbar")
            return
        except ImportError:
            pass

        # 回退 OpenCV QRCodeDetector
        self._detector = cv2.QRCodeDetector()
        self._use_pyzbar = False
        print("[QRDetector] 使用 OpenCV QRCodeDetector")

    def detect(self, frame):
        """
        检测图像中的QR码。
        返回: [{"data": "1".."16", "center": (cx,cy),
                "bbox": [(x1,y1),(x2,y2),(x3,y3),(x4,y4)]}, ...]
        """
        if self._use_pyzbar:
            return self._detect_pyzbar(frame)
        else:
            return self._detect_opencv(frame)

    def _detect_pyzbar(self, frame):
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        decoded = self._decode(gray)
        results = []
        for obj in decoded:
            data = obj.data.decode("utf-8").strip()
            # 解析多边形顶点
            pts = [(int(p.x), int(p.y)) for p in obj.polygon]
            cx = int(sum(p[0] for p in pts) / len(pts))
            cy = int(sum(p[1] for p in pts) / len(pts))
            results.append({
                "data": data,
                "center": (cx, cy),
                "bbox": pts,
            })
        return results

    def _detect_opencv(self, frame):
        data, points, _ = self._detector.detectAndDecode(frame)
        results = []
        if points is not None and data:
            # points shape = (1, 4, 2)
            pts = points[0].astype(int)
            cx = int(np.mean(pts[:, 0]))
            cy = int(np.mean(pts[:, 1]))
            results.append({
                "data": data,
                "center": (cx, cy),
                "bbox": [(int(p[0]), int(p[1])) for p in pts],
            })
        return results

    def detect_multi(self, frame):
        """
        检测多个QR码 (pyzbar天然支持多个, OpenCV需要遍历)。
        返回: 同 detect()
        """
        if self._use_pyzbar:
            return self._detect_pyzbar(frame)
        else:
            # OpenCV QRCodeDetector.detectAndDecodeMulti
            ret, decoded_info, points, _ = (
                self._detector.detectAndDecodeMulti(frame)
            )
            results = []
            if ret and decoded_info:
                for data, pts in zip(decoded_info, points):
                    pts_i = pts.astype(int)
                    cx = int(np.mean(pts_i[:, 0]))
                    cy = int(np.mean(pts_i[:, 1]))
                    results.append({
                        "data": data,
                        "center": (cx, cy),
                        "bbox": [(int(p[0]), int(p[1])) for p in pts_i],
                    })
            return results

    def read_task_sequence(self, frame, task_type=1):
        """
        扫描QR码并返回任务序列。
        task_type: 1=任务1(颜色顺序), 2=任务2(方块放置)
        返回: (qr_number, sequence)
          task_type=1: sequence = ["black","white","red","green","blue"]
          task_type=2: sequence = ["A","B","C"] 或 None
        """
        results = self.detect(frame)
        if not results:
            return None, None

        # 取检测到的第一个有效QR码
        for r in results:
            try:
                qr_num = int(r["data"])
                if 1 <= qr_num <= 16:
                    if task_type == 1:
                        seq = QR_TASK1_MAP.get(qr_num)
                        if seq:
                            return qr_num, seq
                    else:
                        seq = QR_TASK2_MAP.get(qr_num)
                        if seq:
                            return qr_num, seq
            except ValueError:
                continue
        return None, None

    def draw_debug(self, frame, results):
        """在图像上绘制QR码检测结果"""
        output = frame.copy()
        for r in results:
            pts = np.array(r["bbox"], dtype=np.int32)
            cv2.polylines(output, [pts], True, (0, 255, 0), 2)
            cx, cy = r["center"]
            cv2.putText(output, r["data"], (cx - 20, cy - 10),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 0), 2)
        return output
