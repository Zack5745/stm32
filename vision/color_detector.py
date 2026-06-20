# vision/color_detector.py — 颜色物料检测模块
# 检测 Task1 的5色圆柱体和 Task2 的3个白色方块 (A/B/C)

import cv2
import numpy as np
from config import COLOR_THRESHOLDS, TASK1_COLORS


class ColorDetector:
    """颜色物料检测器"""

    def __init__(self, min_area=300, max_area=15000):
        self.min_area = min_area    # 最小轮廓面积
        self.max_area = max_area    # 最大轮廓面积
        self.kernel_open = cv2.getStructuringElement(
            cv2.MORPH_ELLIPSE, (5, 5))
        self.kernel_close = cv2.getStructuringElement(
            cv2.MORPH_ELLIPSE, (9, 9))

    def detect_color(self, frame, color_name):
        """
        检测指定颜色的物体。
        返回: list of dicts:
          [{"center": (cx,cy), "bbox": (x,y,w,h), "area": float,
            "contour": ndarray}, ...]
        """
        hsv = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV)

        thresh = COLOR_THRESHOLDS.get(color_name)
        if thresh is None:
            return []

        mask = cv2.inRange(hsv, thresh["low"], thresh["high"])

        # 红色特殊处理 (H通道有环绕)
        if color_name == "red" and "red2" in COLOR_THRESHOLDS:
            thresh2 = COLOR_THRESHOLDS["red2"]
            mask2 = cv2.inRange(hsv, thresh2["low"], thresh2["high"])
            mask = cv2.bitwise_or(mask, mask2)

        # 形态学处理
        mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN, self.kernel_open)
        mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, self.kernel_close)

        # 查找轮廓
        contours, _ = cv2.findContours(
            mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)

        results = []
        for cnt in contours:
            area = cv2.contourArea(cnt)
            if area < self.min_area or area > self.max_area:
                continue
            x, y, w, h = cv2.boundingRect(cnt)
            M = cv2.moments(cnt)
            if M["m00"] == 0:
                continue
            cx = int(M["m10"] / M["m00"])
            cy = int(M["m01"] / M["m00"])
            results.append({
                "center": (cx, cy),
                "bbox": (x, y, w, h),
                "area": area,
                "contour": cnt,
            })
        return results

    def detect_all_colors(self, frame, colors=None):
        """
        检测所有指定颜色。
        返回: {color_name: [results], ...}
        """
        if colors is None:
            colors = TASK1_COLORS
        all_results = {}
        for color in colors:
            objects = self.detect_color(frame, color)
            if objects:
                all_results[color] = objects
        return all_results

    def detect_block_labels(self, frame):
        """
        检测白色方块上的 A/B/C 标记。
        返回: [{"label": "A"/"B"/"C", "center": (cx,cy), "bbox": (x,y,w,h)}, ...]
        注意: 此函数用于任务2方块识别。
        """
        # 先找到白色方块
        white_objects = self.detect_color(frame, "white")
        results = []

        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        _, binary = cv2.threshold(gray, 0, 255,
                                   cv2.THRESH_BINARY + cv2.THRESH_OTSU)

        for obj in white_objects:
            x, y, w, h = obj["bbox"]
            # 提取方块顶部区域 (标记在顶部)
            roi = binary[max(0, y - h // 4):y + h // 4, x:x + w]

            if roi.size == 0:
                continue

            # 用模板匹配或OCR识别 A/B/C
            label = self._recognize_label(roi)

            # 简单替代方案: 用轮廓形状近似区分
            label = self._simple_label_detect(roi, label)

            results.append({
                "label": label,
                "center": obj["center"],
                "bbox": obj["bbox"],
            })
        return results

    def _recognize_label(self, roi):
        """OCR识别 A/B/C (需要安装 tesseract 或使用 pytesseract)"""
        try:
            import pytesseract
            # 预处理
            roi_inv = cv2.bitwise_not(roi) if np.mean(roi) > 127 else roi
            text = pytesseract.image_to_string(
                roi_inv, config="--psm 10 -c tessedit_char_whitelist=ABC")
            text = text.strip().upper()
            if text in ("A", "B", "C"):
                return text
        except ImportError:
            pass
        return "?"

    def _simple_label_detect(self, roi, fallback):
        """
        简单轮廓特征检测 (不需要OCR的替代方案)。
        根据ROI内轮廓的几何特征区分A/B/C。
        """
        contours, _ = cv2.findContours(
            roi, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        if not contours:
            return fallback

        # 用轮廓面积占比简单区分
        roi_area = roi.shape[0] * roi.shape[1]
        cnt = max(contours, key=cv2.contourArea)
        cnt_area = cv2.contourArea(cnt)
        ratio = cnt_area / roi_area

        if ratio > 0.3:
            return "A"
        elif ratio > 0.2:
            return "B"
        else:
            return "C"

    def draw_debug(self, frame, results):
        """
        在图像上绘制检测结果 (调试用)。
        results: {color_name: [objects]} 或 color_name == "__blocks__"
        """
        output = frame.copy()
        for key, objects in results.items():
            if key == "__blocks__":
                color_bgr = (0, 255, 255)
            else:
                color_map = {
                    "red": (0, 0, 255), "green": (0, 255, 0),
                    "blue": (255, 0, 0), "white": (255, 255, 255),
                    "black": (50, 50, 50), "yellow": (0, 255, 255),
                }
                color_bgr = color_map.get(key, (128, 128, 128))

            for obj in objects:
                cx, cy = obj["center"]
                x, y, w, h = obj["bbox"]
                cv2.circle(output, (cx, cy), 5, color_bgr, -1)
                cv2.rectangle(output, (x, y), (x + w, y + h), color_bgr, 2)

                label = key
                if "label" in obj:
                    label = f"{key}[{obj['label']}]"
                cv2.putText(output, label, (x, y - 5),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, color_bgr, 1)

        return output
