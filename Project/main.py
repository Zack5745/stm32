# Raspberry Pi: ?? /dev/ttyUSB0 ? /dev/ttyAMA0
import Car

if __name__ == "__main__":
    # 实例化car对象
    car = Car.Car(
        com='/dev/ttyUSB0'
    )

    del car
