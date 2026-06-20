# vision/config.py — 比赛配置常量
# 场地尺寸 (mm)
FIELD_WIDTH = 2440
FIELD_HEIGHT = 3660
HOME_SIZE = 320

# 任务1 目标区 — 同心圆环半径及对应分值 (由内向外)
TASK1_RINGS = [
    (25, 10),
    (45, 8),
    (65, 6),
    (85, 4),
    (105, 2),
]

# 任务2 颁奖台尺寸
PODIUM_CHAMPION = 36   # 冠军台高 mm
PODIUM_RUNNERUP = 18   # 亚军台高 mm
PODIUM_BASE = 0        # 季军在地面

# ===== 物料规格 =====
CYLINDER_DIAMETER = 40  # mm
CYLINDER_HEIGHT = 40    # mm
BLOCK_SIZE = 50         # mm (近似)

# ===== 颜色HSV阈值 (OpenCV: H 0-180, S 0-255, V 0-255) =====
# 这些值需要在赛场实际照明下校准
COLOR_THRESHOLDS = {
    "black":  {"low": (0, 0, 0),    "high": (180, 255, 60)},
    "white":  {"low": (0, 0, 180),  "high": (180, 40, 255)},
    "red":    {"low": (0, 100, 80), "high": (10, 255, 255)},
    "red2":   {"low": (160, 100, 80), "high": (180, 255, 255)},
    "green":  {"low": (40, 80, 40), "high": (90, 255, 255)},
    "blue":   {"low": (95, 80, 40), "high": (130, 255, 255)},
    "yellow": {"low": (20, 100, 80), "high": (35, 255, 255)},
}

# Task 1 目标圆柱颜色列表（按识别顺序）
TASK1_COLORS = ["black", "white", "red", "green", "blue"]

# ===== QR码映射表 (根据附录A和B) =====
# QR号码 1-16 → 对应任务序列
# 附录A: 任务1颜色搬运顺序
QR_TASK1_MAP = {
    1:  ["black", "white", "red", "green", "blue"],
    2:  ["white", "red", "green", "blue", "black"],
    3:  ["red", "green", "blue", "black", "white"],
    4:  ["green", "blue", "black", "white", "red"],
    5:  ["blue", "black", "white", "red", "green"],
    6:  ["black", "green", "white", "blue", "red"],
    7:  ["white", "blue", "red", "green", "black"],
    8:  ["red", "black", "green", "white", "blue"],
    9:  ["green", "white", "blue", "red", "black"],
    10: ["blue", "red", "black", "green", "white"],
    11: ["black", "blue", "green", "red", "white"],
    12: ["white", "green", "red", "blue", "black"],
    13: ["red", "white", "blue", "black", "green"],
    14: ["green", "red", "black", "white", "blue"],
    15: ["blue", "green", "white", "black", "red"],
    16: ["black", "red", "blue", "green", "white"],
}

# 附录B: 任务2方块放置顺序 (A=冠军台, B=亚军台, C=季军台)
QR_TASK2_MAP = {
    1:  ["A", "B", "C"],
    2:  ["A", "C", "B"],
    3:  ["B", "A", "C"],
    4:  ["B", "C", "A"],
    5:  ["C", "A", "B"],
    6:  ["C", "B", "A"],
    7:  ["A", "B", "C"],
    8:  ["B", "A", "C"],
    9:  ["A", "C", "B"],
    10: ["C", "A", "B"],
    11: ["C", "B", "A"],
    12: ["B", "C", "A"],
    13: ["A", "C", "B"],
    14: ["B", "A", "C"],
    15: ["A", "B", "C"],
    16: ["B", "C", "A"],
}

# 附录B 方块对应目标台 (A→冠军, B→亚军, C→季军)
BLOCK_TO_PODIUM = {"A": 2, "B": 1, "C": 0}   # 2=冠军, 1=亚军, 0=季军
PODIUM_HEIGHTS = {0: 0, 1: 18, 2: 36}          # mm

# ===== UART通信配置 =====
UART_DEVICE = "/dev/ttyAMA0"
UART_BAUD = 115200
UART_TIMEOUT = 0.1   # 读超时 (s)
UART_RESPONSE_TIMEOUT = 15.0  # 等待STM32完成回复的超时 (s)

# ===== 任务编号常量 =====
TASK_MOVE = 1          # 移动到XY (mm)
TASK_TURN = 2          # 转向 (度)
TASK_SLIDER = 3        # 滑轨位置 (0-6)
TASK_SLIDER_TURN = 4   # 滑轨旋转 (0=IN, 1=OUT)
TASK_PICK = 5          # 取物料 (Dir 1-5, From 0=圆柱 1=方块)
TASK_PLACE = 6         # 放物料 (Dir 1-5, Target 0/1/2/3)
TASK_CALIBRATE = 7     # 角度回正
TASK_CAMERA_SERVO = 8  # 摄像头舵机 (0=收, 1=伸)
TASK_FINE_MOVE = 9     # 精细移动 (mm, 高精度)
TASK_SET_SPEED = 10    # 设置速度/加速度

# 滑轨位置
SLIDER_PICK = 0         # 取物高度 (地面)
SLIDER_RUNNERUP = 1     # 亚军高度
SLIDER_CHAMPION = 2     # 冠军高度
SLIDER_CAMERA = 3       # 摄像头位置
SLIDER_LOOK_JI = 4      # 季军观察+打开夹爪
SLIDER_LOOK_YA = 5      # 亚军观察
SLIDER_UP = 6           # 最上位置

# ===== 导航速度预设 =====
SPEED_FAST = 350
SPEED_NORMAL = 200
SPEED_SLOW = 150
ACC_FAST = 150
ACC_NORMAL = 150
ACC_SLOW = 100

# ===== 关键场地坐标 (mm, 以HOME中心为原点) =====
# 这些坐标需根据实际场地标定
FIELD_ORIGIN_HOME = (0, 0)          # HOME区域中心
MATERIAL_LEFT_CENTER = (-600, 800)  # 左侧物料区中心 (5个圆柱)
MATERIAL_RIGHT_CENTER = (600, 800)  # 右侧物料区中心 (3个方块)
TARGET_RINGS_CENTER = (0, 1700)     # 场地中央目标环中心
PODIUM_AREA = (0, 2700)             # 颁奖台区域

# Task 1 物料区5个圆柱位置 (相对于左侧物料区中心)
CYLINDER_POSITIONS = [
    (-80, -80), (0, -80), (80, -80),
    (-40, 80), (40, 80),
]

# Task 2 物料区3个方块位置 (相对于右侧物料区中心)
BLOCK_POSITIONS = [
    (-50, -50), (0, -50), (50, -50),
]

# ===== 相机参数 =====
CAMERA_WIDTH = 640
CAMERA_HEIGHT = 480
CAMERA_FPS = 30
CAMERA_FOV_H = 62.2   # 水平视场角 (度) — 需实际标定
CAMERA_FOV_V = 48.8   # 垂直视场角 (度)
CAMERA_HEIGHT_MM = 200  # 摄像头离地高度 (mm)
