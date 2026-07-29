import Camera
import Uart

com = '/dev/ttyUSB0'
uart = Uart.Uart(com)
cam = Camera.Camera('/dev/v4l/by-path/platform-xhci-hcd.13.auto-usb-0:1:1.0-video-index0')

cam.start()

cam.get_circle_center()

cam.close()



