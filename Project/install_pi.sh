#!/bin/bash
# ============================================
# ??? ??????
# ??: chmod +x install_pi.sh && ./install_pi.sh
# ============================================

set -e

echo "=== ???? ==="
sudo apt update

echo ""
echo "=== ?????? ==="
sudo apt install -y python3-pip python3-opencv python3-numpy

echo ""
echo "=== ?? Python ?? ==="
pip3 install --break-system-packages pyserial scikit-learn

echo ""
echo "=== ?????? (??) ==="
if [ ! -d "/home/pi/venv" ]; then
    python3 -m venv /home/pi/venv
    /home/pi/venv/bin/pip install --upgrade pip
    /home/pi/venv/bin/pip install opencv-python numpy pyserial scikit-learn
    echo "????????: /home/pi/venv"
else
    echo "???????: /home/pi/venv"
fi

echo ""
echo "=== ???? ==="
echo "--- ?? ---"
ls -la /dev/ttyUSB* 2>/dev/null || echo "  ??? USB-UART (/dev/ttyUSB0)"
ls -la /dev/ttyAMA* 2>/dev/null || echo "  ????? UART (/dev/ttyAMA0)"

echo ""
echo "--- ??? ---"
ls -la /dev/video* 2>/dev/null || echo "  ????????"
v4l2-ctl --list-devices 2>/dev/null || echo "  (?? v4l-utils ?????: sudo apt install v4l-utils)"

echo ""
echo "=== ?????? (??? /dev/ttyAMA0) ==="
echo "  ?? sudo raspi-config ? Interface Options ? Serial Port"
echo "    - login shell over serial: NO"
echo "    - serial port hardware: YES"
echo "  ????: sudo reboot"

echo ""
echo "=== ???? ==="
echo "???:"
echo "  1. ????????????"
echo "  2. ?? test.py ?? com='...' ??"
echo "  3. ??: python3 test.py"
