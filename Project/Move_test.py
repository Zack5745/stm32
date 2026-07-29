import Uart
import time
import Camera

com = '/dev/ttyUSB0'
uart = Uart.Uart(com)

# uart.car_move_xy_cm(10,0)

#uart.car_move_angle(-180)

uart.car_move_calibration()

# uart.arm_move_height(height="place_ground", wait=True)

# time.sleep(2)
uart.arm_move_height(height="first", wait=True)

uart.arm_move_stretch(pos="out", wait=True)

# uart.arm_move_height(height="second", wait=True)

# uart.arm_upload(2, "low", True)
