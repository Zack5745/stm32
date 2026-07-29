import cv2
import numpy as np
import os
import datetime
from pathlib import Path
from sklearn.cluster import KMeans

# ----------- 图像预处理参数 -----------
CLAHE_CLIP = 2.0
CLAHE_TILE = (8,8)
GAMMA = 1.2

# ----------- 全局映射字典 -----------
color_dict = {'Red': 1, 'Green': 2, 'Blue': 3, 'Black': 4, 'White': 5}

# ----------- 调试图像保存相关 -----------
BASE_DIR = str(Path.home())  # 桌面路径
LOG_FILE = os.path.join(BASE_DIR, "dominant_hsv_log.txt")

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
    sub_dirs = ['circle', 'color']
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

def log_dominant_hsv(hsv):
    """保存时间戳 + HSV到txt文件"""
    h, s, v = hsv
    timestamp = get_timestamp()
    with open(LOG_FILE, "a") as f:
        f.write(f"{timestamp},{h},{s},{v}\n")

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

def clahe_equalize(img, clip=CLAHE_CLIP, tile=CLAHE_TILE):
    lab = cv2.cvtColor(img, cv2.COLOR_BGR2LAB)
    l, a, b = cv2.split(lab)
    clahe = cv2.createCLAHE(clipLimit=clip, tileGridSize=tile)
    l = clahe.apply(l)
    lab = cv2.merge((l, a, b))
    return cv2.cvtColor(lab, cv2.COLOR_LAB2BGR)

def gamma_correction(img, gamma=GAMMA):
    invGamma = 1.0 / gamma
    table = np.array([((i / 255.0) ** invGamma) * 255 for i in np.arange(256)]).astype("uint8")
    return cv2.LUT(img, table)

def preprocess(frame):
    frame_clahe = clahe_equalize(frame)
    frame_gamma = gamma_correction(frame_clahe)
    return frame_gamma

def estimate_bg_brightness(img, sample_ratio=0.05):
    h, w = img.shape[:2]
    sample_h = int(h*sample_ratio)
    sample_w = int(w*sample_ratio)
    edges = [img[:sample_h, :, :], img[-sample_h:, :, :],
             img[:, :sample_w, :], img[:, -sample_w:, :]]
    v_values = []
    for edge in edges:
        hsv = cv2.cvtColor(edge, cv2.COLOR_BGR2HSV)
        v_values.append(np.mean(hsv[:,:,2]))
    return np.mean(v_values)

def get_color_name(hsv, v_bg, v_raw):
    h, s, v = hsv
    # 黑色优先判断
    if v_raw <= 0.55 * v_bg or v_raw <= 100:
        return 'Black'
    # 白色判断
    if v >= 0.85 * v_bg and s <= 50:
        return 'White'
    # 红绿蓝判定
    if (0 <= h <= 10 or 170 <= h <= 180) and s >= 50 and v >= 50:
        return 'Red'
    elif 35 <= h <= 90 and s >= 40 and v >= 50:
        return 'Green'
    elif 100 <= h <= 130 and s >= 40 and v >= 50:
        return 'Blue'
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


def detect_color(frame):
    """
    使用 KMeans 聚类检测主色调
    """
    # 原图亮度用于黑色判定
    crop_x, crop_y, crop_w, crop_h = 220, 100, 100, 100

    frame_orig = frame.copy()
    cv2.rectangle(frame_orig, (crop_x, crop_y), (crop_x+crop_w, crop_y+crop_h), (0,255,255), 2)
    save_debug_image(frame_orig, save_dirs['color'], "frame_with_crop", None)

    cropped_raw = crop_at(frame, crop_x, crop_y, crop_w, crop_h)
    hsv_raw = cv2.cvtColor(cropped_raw, cv2.COLOR_BGR2HSV)
    v_raw_mean = np.mean(hsv_raw[:,:,2])

    # CLAHE + Gamma增强
    frame_proc = preprocess(frame)
    cropped_proc = crop_at(frame_proc, crop_x, crop_y, crop_w, crop_h)
    save_debug_image(cropped_proc, save_dirs['color'], "color_cropped", None)

    v_bg = estimate_bg_brightness(frame_proc)

    hsv_cropped = cv2.cvtColor(cropped_proc, cv2.COLOR_BGR2HSV)
    pixels = hsv_cropped.reshape(-1,3)

    kmeans = KMeans(n_clusters=3, n_init=10, random_state=42)
    labels = kmeans.fit_predict(pixels)
    centers = kmeans.cluster_centers_.astype(int)
    counts = np.bincount(labels)
    dominant_hsv = centers[np.argmax(counts)]

    # 打印 HSV
    print("Dominant HSV:", dominant_hsv, "V_bg:", v_bg, "V_raw:", v_raw_mean)
    log_dominant_hsv(dominant_hsv)

    color_name = get_color_name(dominant_hsv, v_bg, v_raw_mean)
    return color_dict[color_name] if color_name else 0


