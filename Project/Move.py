import Uart
import time
import Camera
com = '/dev/ttyUSB0'
uart = Uart.Uart(com)
cam = Camera.Camera(1)

cam.start()
uart.car_ready()

'''

# scan_qr
uart.car_move_xy_cm(-30, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, 57)
uart.car_move_calibration()
time.sleep(2)

# 1
uart.car_move_xy_cm(-6, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, 49)
uart.car_move_calibration()

# fetch
uart.arm_move_height(height="low", wait=True)
disc_id = cam.get_valid_code(duration_frames=10, mode='color')
uart.arm_upload(disc_id, "low")

# 2
uart.car_move_xy_cm(0, 17)
uart.car_move_angle(-90)
uart.car_move_xy_cm(0, 19)

# fetch
uart.arm_move_height(height="high", wait=True)
uart.arm_move_height(height="low", wait=True)
disc_id = cam.get_valid_code(duration_frames=10, mode='color')
uart.arm_upload(disc_id, "low")

# 3
uart.car_move_xy_mm(120,465)
uart.car_move_calibration()

# fetch
uart.arm_move_height(height="high", wait=True)
uart.arm_move_height(height="low", wait=True)
disc_id = cam.get_valid_code(duration_frames=10, mode='color')
uart.arm_upload(disc_id, "low")

# 4
uart.car_move_xy_mm(-120,465)
uart.car_move_calibration()

# fetch
uart.arm_move_height(height="high", wait=True)
uart.arm_move_height(height="low", wait=True)
disc_id = cam.get_valid_code(duration_frames=10, mode='color')
uart.arm_upload(disc_id, "low")

# 5
uart.car_move_xy_cm(-34, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, 36)
uart.car_move_calibration()

# fetch
uart.arm_move_height(height="high", wait=True)
uart.arm_move_height(height="low", wait=True)
disc_id = cam.get_valid_code(duration_frames=10, mode='color')
uart.arm_upload(disc_id, "low")

cam.close()
'''


'''
# a
uart.car_move_angle(90)
uart.car_move_xy_cm(0, -23)
uart.car_move_calibration()
uart.car_move_xy_cm(49, 0)
uart.car_move_calibration()

uart.arm_move_height(height="high", wait=True)
dx,dy = cam.get_circle_center(1)
print(dx,dy)
mx=round(0.3211*dx-0.7135)
my=round(-0.3341*dy+0.1856)
uart.car_move_xy_mm(mx,my)
uart.arm_move_height(height="test", wait=True)

# c
uart.car_move_calibration()
uart.car_move_xy_cm(0, -85)
uart.car_move_calibration()

uart.arm_move_height(height="high", wait=True)
dx,dy = cam.get_circle_center(1)
print(dx,dy)
mx=round(0.3211*dx-0.7135)
my=round(-0.3341*dy+0.1856)
uart.car_move_xy_mm(mx,my)
uart.arm_move_height(height="test", wait=True)

# e
uart.car_move_calibration()
uart.car_move_xy_cm(0, -62)
uart.car_move_angle(90)
uart.car_move_xy_cm(0, 51)
uart.car_move_angle(90)

uart.arm_move_height(height="high", wait=True)
dx,dy = cam.get_circle_center(1)
print(dx,dy)
mx=round(0.3211*dx-0.7135)
my=round(-0.3341*dy+0.1856)
uart.car_move_xy_mm(mx,my)
uart.arm_move_height(height="test", wait=True)

# d
uart.car_move_xy_cm(-9, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, -50)
uart.car_move_calibration()

uart.arm_move_height(height="high", wait=True)
dx,dy = cam.get_circle_center(1)
print(dx,dy)
mx=round(0.3211*dx-0.7135)
my=round(-0.3341*dy+0.1856)
uart.car_move_xy_mm(mx,my)
uart.arm_move_height(height="test", wait=True)

# b
uart.car_move_calibration()
uart.car_move_xy_cm(0, -76)
uart.car_move_calibration()
uart.car_move_xy_cm(-2, 0)

uart.arm_move_height(height="high", wait=True)
dx,dy = cam.get_circle_center(1)
print(dx,dy)
mx=round(0.3211*dx-0.7135)
my=round(-0.3341*dy+0.1856)
uart.car_move_xy_mm(mx,my)
uart.arm_move_height(height="test", wait=True)

cam.close()
'''


# back
uart.car_move_xy_cm(0, 113)
uart.car_move_angle(-90)
uart.car_move_xy_cm(0, 37)
uart.car_move_angle(-90)

#1-1
uart.car_move_calibration()
uart.car_move_xy_cm(0, -59)
uart.car_move_calibration()
uart.car_move_angle(90)
uart.car_move_calibration()
uart.car_move_xy_cm(0, -25)
uart.car_move_calibration()


'''
#1-2
uart.car_move_calibration()
uart.car_move_xy_cm(0, -42)
uart.car_move_calibration()
uart.car_move_xy_cm(8, 0)

#1-3
uart.car_move_calibration()
uart.car_move_xy_cm(-8, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, -41)

'''

'''
#ya
uart.car_move_calibration()
uart.car_move_xy_cm(0, -45)
uart.car_move_angle(90)
uart.car_move_xy_cm(0, -105)

#guan
uart.car_move_calibration()
uart.car_move_xy_cm(0, -27)

#ji
uart.car_move_calibration()
uart.car_move_xy_cm(0, -27)


#back
uart.car_move_calibration()
uart.car_move_xy_cm(-15, 0)
uart.car_move_calibration()
uart.car_move_xy_cm(0, 27)
uart.car_move_angle(-90)
uart.car_move_xy_cm(0, 180)
'''
uart.close()
