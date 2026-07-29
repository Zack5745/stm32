# Raspberry Pi: ????? /dev/ttyUSB0 (USB-UART) ? /dev/ttyAMA0 (??UART)
# ????? OpenCV index: 0=????, 1=????
import Car
import time

if __name__ == "__main__":
    # 实例化car对象
    while True:
        # ==========================================
        # ?????????????????:
        #   ls /dev/v4l/by-path/
        #   ls /dev/v4l/by-id/
        #   ????????? camera_f / camera_g
        # ==========================================
        car = Car.Car(
            com='/dev/ttyUSB0'
        )

        car.car_ready()

        car.cameraF.start()

        car.scan_qr_task1()

        # car.move_to_qr_position_task1()

        car.cameraF.close()

        car.cameraG.start()

        car.fetch_task1_item1()

        car.fetch_task1_item2()

        car.fetch_task1_item3()

        car.fetch_task1_item4()

        car.fetch_task1_item5()

        car.process_unknown_color()

        car.place_task1_place_a()

        car.place_task1_place_b()

        car.place_task1_place_c()

        car.place_task1_place_d()

        car.place_task1_place_e()

        car.cameraG.close()

        car.cameraF.start()

        # car.move_to_qr_position_task2()

        car.scan_qr_task2()

        car.cameraF.close()

        car.cameraG.start()

        car.fetch_task2_item3()

        car.fetch_task2_item2()

        car.fetch_task2_item1()

        car.place_task2_place_2nd()

        car.place_task2_place_1st()

        car.place_task2_place_3rd()

        car.back_to_home()

        car.cameraG.close()

        del car
