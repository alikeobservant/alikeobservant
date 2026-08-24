import csv
import sys
import time
from datetime import datetime

import serial
from serial.tools import list_ports

BAUD = 115200
LOG_FILE = "mk_us_full_arm_control_log.csv"

VALID_KEYS = {
    "a",
    "d",
    "w",
    "s",
    "q",
    "e",
    "f",
    "g",
    "y",
    "u",
    "r",
    "x",
    "h",
}


def find_arduino_port():
    """
    Find a likely Arduino serial port on macOS.
    """
    ports = list(list_ports.comports())

    preferred_prefixes = (
        "/dev/cu.usbmodem",
        "/dev/cu.usbserial",
        "/dev/cu.wchusbserial",
        "/dev/cu.SLAB_USBtoUART",
    )

    for port in ports:
        if port.device.startswith(preferred_prefixes):
            return port.device

    return None


def get_key():
    """
    Read one keypress immediately without requiring Enter.
    Designed for macOS Terminal.
    """
    import termios
    import tty

    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)

    try:
        tty.setraw(fd)
        key = sys.stdin.read(1)

        if key == "\x1b":
            return "esc"

        return key.lower()
    finally:
        termios.tcsetattr(
            fd,
            termios.TCSADRAIN,
            old_settings,
        )


def print_banner():
    print()
    print(" __  __ _  __      _   _ ____  ")
    print("|  \\/  | |/ /     | | | / ___| ")
    print("| |\\/| | ' / _____| | | \\___ \\ ")
    print("| |  | | . \\|_____| |_| |___) |")
    print("|_|  |_|_|\\_\\      \\___/|____/ ")
    print()
    print("  Welcome to the MK-US control interface V0.3")
    print()


def print_commands():
    print("PYTHON CONTROL COMMANDS:")
    print("  A = Base left")
    print("  D = Base right")
    print("  W = Shoulder up + wrist compensation down")
    print("  S = Shoulder down + wrist compensation up")
    print("  Q = Manual wrist up")
    print("  E = Manual wrist down")
    print("  F = Manual forearm up")
    print("  G = Manual forearm down")
    print("  Y = Close gripper slightly")
    print("  U = Open gripper slightly")
    print("  R = Report positions")
    print("  X = Detach all servos")
    print("  H = Help")
    print("  ESC = Quit Python controller")
    print()


def read_available_lines(arduino, wait_time=0.05):
    time.sleep(wait_time)
    lines = []

    while arduino.in_waiting > 0:
        line = (
            arduino.readline()
            .decode("utf-8", errors="ignore")
            .strip()
        )

        if line:
            lines.append(line)

    return lines


def log_response(writer, key, response):
    writer.writerow([
        datetime.now().isoformat(),
        key,
        response,
    ])


def main():
    print_banner()

    port = find_arduino_port()

    if port is None:
        print("ERROR: No likely Arduino serial port was found.")
        print()
        print("Connect the Arduino, then run:")
        print("  ls /dev/cu.*")
        return

    print(f"Connecting to Arduino on {port}...")

    try:
        arduino = serial.Serial(
            port,
            BAUD,
            timeout=0.2,
        )
    except serial.SerialException as error:
        print(f"ERROR: Could not open {port}")
        print(error)
        print()
        print("Make sure Arduino Serial Monitor is closed.")
        return

    time.sleep(2)

    print("Connected.")
    print_commands()

    startup_lines = read_available_lines(
        arduino,
        wait_time=0.3,
    )

    for line in startup_lines:
        print(line)

    try:
        with open(
            LOG_FILE,
            mode="a",
            newline="",
        ) as file:
            writer = csv.writer(file)

            if file.tell() == 0:
                writer.writerow([
                    "timestamp",
                    "key_sent",
                    "arduino_response",
                ])

            print()
            print("Full arm controller active.")
            print("Press keys directly. Do not press Enter.")
            print()

            while True:
                key = get_key()

                if key == "esc":
                    print()
                    print("Quitting Python controller.")
                    break

                if key not in VALID_KEYS:
                    print(
                        "Unknown key. Use "
                        "A/D/W/S/Q/E/F/G/Y/U/R/X/H or ESC."
                    )
                    continue

                print(f"SENDING | {key}")
                arduino.write(key.encode("utf-8"))

                responses = read_available_lines(arduino)

                if responses:
                    for response in responses:
                        print(response)
                        log_response(
                            writer,
                            key,
                            response,
                        )
                else:
                    print("No response from Arduino.")
                    log_response(writer, key, "")

                file.flush()

    except KeyboardInterrupt:
        print()
        print("Stopped with Control-C.")

    finally:
        arduino.close()
        print("Serial connection closed.")


if __name__ == "__main__":
    main()
