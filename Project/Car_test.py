# Raspberry Pi: ?? /dev/ttyUSB0 ? /dev/ttyAMA0
import Car
import time

if __name__ == "__main__":
    # 实例化car对象
    car = Car.Car(
        com='/dev/ttyUSB0'
    )

    # car.uart.car_move_angle(-180)
    # car.move_and_calibrate(dy=2)
    # car.move_and_calibrate(dx=42, dy=10)
    # car.move_and_calibrate(dx=50, dy=-125)
    car.car_ready()
    # car.uart.car_move_angle(-180)

    car.cameraG.start()

    # task1

    # car.move_with_correct(target_center=(155, 295), max_r=95)
    # car.fetch_task_color(2)
    # car.move_and_calibrate(dx=-5)

    car.uart.arm_move_height("second", True)
    car.place_disc(1,"low")

    # task2
    # car.uart.arm_move_height("second", False)
    # car.uart.arm_move_stretch("out", True)
    # car.place_disc(1,"second")

    car.cameraG.close()

    del car
