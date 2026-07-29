import cv2
import numpy as np
import os
import datetime
from sklearn.cluster import KMeans

# ----------- 全局映射字典 -----------
color_dict = {'Red': 1, 'Green': 2, 'Blue': 3, 'Black': 4, 'White': 5}
letter_dict = {'A': 1, 'B': 2, 'C': 3}

# ----------- 调试图像保存相关 -----------

BASE_DIR = "/home/radxa"  # 桌面路径

def get_timestamp():
    """生成当前时间戳字符串"""
    return datetime.datetime.now().strftime("%Y%m%d_%H%M%S")

def init_save_dirs():
    """
    初始化调试图像保存目录结构，生成 circle/color/letter 三类子目录
    :return: 保存路径字典 + 顶层时间戳
    """
    timestamp = get_timestamp()
    root_path = os.path.join(BASE_DIR, timestamp)
    sub_dirs = ['circle', 'color', 'letter']
    paths = {}

    for sub in sub_dirs:
        dir_path = os.path.join(root_path, sub)
        os.makedirs(dir_path, exist_ok=True)
        paths[sub] = dir_path

    return paths, timestamp

def save_debug_image(img, folder_path, prefix, timestamp=None):
    """
    保存调试图像到指定目录
    :param img: 要保存的图像
    :param folder_path: 对应子目录路径
    :param prefix: 文件名前缀
    :param timestamp: 时间戳，可选
    """
    if timestamp is None:
        timestamp = get_timestamp()
    filename = f"{prefix}_{timestamp}.jpg"
    save_path = os.path.join(folder_path, filename)
    cv2.imwrite(save_path, img)

# ----------- 功能函数部分 -----------

def qr_scan(frame):
    """
    扫描二维码内容（应为数字）
    :param frame: 图像帧
    :return: 成功时返回整数，否则 None
    """
    qrcode = cv2.QRCodeDetector()
    QR, points, code = qrcode.detectAndDecode(frame)
    if code is None:
        return None
    return int(QR) if QR.isdigit() else None

def crop_at(img, x, y, width, height):
    """从图像中裁剪指定区域"""
    h, w = img.shape[:2]
    end_x = min(x + width, w)
    end_y = min(y + height, h)
    return img[y:end_y, x:end_x]

def get_color_name(hsv):
    """
    将 HSV 值映射为颜色名称
    """
    h, s, v = hsv
    if v < 70:
        return "Black"
    if v > 190:
        return "White"
    if (0 <= h <= 10 or 170 <= h <= 180) and s >= 60 and v >= 70:
        return "Red"
    elif 35 <= h <= 85 and s >= 60 and v >= 70:
        return "Green"
    elif 100 <= h <= 140 and s >= 60 and v >= 70:
        return "Blue"
    return None

def get_letter(convexity, solidity=0.0):
    """
    根据几何特征识别字母类别
    """
    if 0.65 <= convexity <= 0.80:
        return 'A'
    elif 0.90 <= convexity <= 1.00:
        return 'B'
    elif 0.30 <= convexity <= 0.45:
        return 'C'
    elif 0.80 < convexity < 1.00 and solidity > 0.70:
        return 'B'
    elif 0.45 < convexity < 0.65 and solidity < 0.40:
        return 'C'
    else:
        return None

# 初始化保存路径（只执行一次）
save_dirs, global_ts = init_save_dirs()

def detect_circles(frame, min_r, max_r, mark_point=(300, 190)):
    """
    检测圆形并返回圆心坐标
    """
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    blurred = cv2.GaussianBlur(gray, (5, 5), 0)

    save_debug_image(blurred, save_dirs['circle'], "circle_blurred", None)

    circles = cv2.HoughCircles(
        blurred,
        cv2.HOUGH_GRADIENT,
        dp=1,
        minDist=20,
        param1=50,
        param2=30,
        minRadius=min_r,
        maxRadius=max_r
    )

    circle_centers = []
    debug_vis = frame.copy()

    if circles is not None:
        circles = np.uint16(np.around(circles))
        for i in circles[0, :]:
            x, y, r = i
            circle_centers.append((x, y))
            #
            cv2.circle(debug_vis, (x, y), r, (0, 255, 0), 2)
            #
            cv2.circle(debug_vis, (x, y), 3, (0, 0, 255), -1)
            #
            cv2.putText(debug_vis, f"({x},{y})", (x + 5, y - 5),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 0), 1)

    if mark_point is not None:
        px, py = mark_point
        cv2.drawMarker(debug_vis, (px, py), (0, 0, 255),
                       markerType=cv2.MARKER_CROSS, markerSize=10, thickness=2)
        cv2.putText(debug_vis, f"mark({px},{py})", (px + 5, py - 10),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 255), 1)

    save_debug_image(debug_vis, save_dirs['circle'], "circle_detected", None)

    return circle_centers

def apply_circle_mask(img, center, radius):
    """
    生成圆形掩膜并提取对应区域
    """
    h, w = img.shape[:2]
    mask = np.zeros((h, w), dtype=np.uint8)
    cv2.circle(mask, center, radius, 255, -1)

    masked = cv2.bitwise_and(img, img, mask=mask)
    result = np.full_like(img, 255)
    np.copyto(result, masked, where=(mask[..., None] == 255))
    return result

def detect_color(frame):
    """
    使用 KMeans 聚类检测主色调
    """
    cropped = crop_at(frame, 270, 100, 150, 150)
    save_debug_image(cropped, save_dirs['color'], "color_cropped", None)

    hsv_cropped = cv2.cvtColor(cropped, cv2.COLOR_BGR2HSV)
    pixels = hsv_cropped.reshape(-1, 3)

    kmeans = KMeans(n_clusters=3, n_init=10, random_state=42)
    labels = kmeans.fit_predict(pixels)
    centers = kmeans.cluster_centers_.astype(int)

    counts = np.bincount(labels)
    dominant_hsv = centers[np.argmax(counts)]

    print("Dominant HSV:", dominant_hsv)
    color_name = get_color_name(dominant_hsv)
    return color_dict[color_name] if color_name else 0

def recognize_letter(frame):
    """
    圆形区域内识别字母 A/B/C
    """
    cropped = crop_at(frame, 230, 60, 270, 270)
    save_debug_image(cropped, save_dirs['letter'], "letter_cropped", None)

    centers = detect_circles(cropped, min_r=125, max_r=145)
    center = centers[0] if centers else (370, 220)

    masked_img = apply_circle_mask(cropped, center, radius=130)
    save_debug_image(masked_img, save_dirs['letter'], "letter_masked", None)

    gray = cv2.cvtColor(masked_img, cv2.COLOR_BGR2GRAY)
    blurred = cv2.GaussianBlur(gray, (5, 5), 0)
    _, thresh = cv2.threshold(blurred, 0, 255, cv2.THRESH_BINARY_INV + cv2.THRESH_OTSU)

    kernel = np.ones((3, 3), np.uint8)
    cleaned = cv2.morphologyEx(thresh, cv2.MORPH_OPEN, kernel)
    save_debug_image(cleaned, save_dirs['letter'], "letter_cleaned", None)

    contours, _ = cv2.findContours(cleaned, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    if not contours:
        return 0

    largest_contour = max(contours, key=cv2.contourArea)
    x, y, w, h = cv2.boundingRect(largest_contour)

    contour_area = cv2.contourArea(largest_contour)
    bbox_area = w * h
    solidity = contour_area / float(bbox_area) if bbox_area > 0 else 0

    hull = cv2.convexHull(largest_contour)
    hull_area = cv2.contourArea(hull)
    convexity = contour_area / float(hull_area) if hull_area > 0 else 0

    print(f"convexity = {convexity:.3f}, solidity = {solidity:.3f}")

    letter = get_letter(convexity, solidity)
    return letter_dict.get(letter, 0)
