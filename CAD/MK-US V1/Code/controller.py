import serial
import time
import csv
from datetime import datetime
import sys

PORT = "COM4"
BAUD = 115200

LOG_FILE = "mk_us_full_arm_control_log.csv"


def get_key():
    if sys.platform.startswith("win"):
        import msvcrt
        key = msvcrt.getch()

        if key == b"\x1b":
            return "esc"

        try:
            return key.decode("utf-8").lower()
        except UnicodeDecodeError:
            return ""
    else:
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
            termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)


def print_banner():
    print()
    print(" __  __ _  __      _   _ ____  ")
    print("|  \\/  | |/ /     | | | / ___| ")
    print("| |\\/| | ' / _____| | | \\___ \\ ")
    print("| |  | | . \\|_____| |_| |___) |")
    print("|_|  |_|_|\\_\\      \\___/|____/ ")
    print()
    print("  Welcome to the MK-US control interface V0.1")
    print()


def print_commands():
    print("PYTHON CONTROL COMMANDS:")
    print("  A = Base left")
    print("  D = Base right")
    print("  W = Shoulder up + forearm compensation down")
    print("  S = Shoulder down + forearm compensation up")
    print("  Q = Manual forearm up")
    print("  E = Manual forearm down")
    print("  T = Run automatic pickup/touch routine")
    print("  R = Report positions")
    print("  X = Detach all servos")
    print("  H = Help")
    print("  ESC = Quit Python controller")
    print()


def read_available_lines(arduino, wait_time=0.05):
    time.sleep(wait_time)

    lines = []

    while arduino.in_waiting > 0:
        line = arduino.readline().decode("utf-8", errors="ignore").strip()
        if line:
            lines.append(line)

    return lines


def read_auto_routine_lines(arduino, writer, key, timeout_seconds=15):
    """
    For the T routine, keep reading until Arduino says the auto routine is complete.
    """
    start_time = time.time()

    while True:
        lines = read_available_lines(arduino, wait_time=0.1)

        for line in lines:
            print(line)
            writer.writerow([
                datetime.now().isoformat(),
                key,
                line
            ])

            if "AUTO | Routine complete" in line:
                return

        if time.time() - start_time > timeout_seconds:
            print("WARNING | Auto routine read timeout.")
            return


def main():
    print_banner()
    print("Connecting to Arduino on COM4...")

    try:
        arduino = serial.Serial(PORT, BAUD, timeout=0.2)
    except serial.SerialException as e:
        print(f"ERROR: Could not open {PORT}")
        print(e)
        return

    time.sleep(2)

    print("Connected.")
    print_commands()

    startup_lines = read_available_lines(arduino, wait_time=0.3)
    for line in startup_lines:
        print(line)

    with open(LOG_FILE, mode="a", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["timestamp", "key_sent", "arduino_response"])

        print()
        print("Full arm controller active. Press keys directly. No Enter needed.")
        print()

        while True:
            key = get_key()

            if key == "esc":
                print("Quitting Python controller.")
                break

            if key in ["a", "d", "w", "s", "q", "e", "t", "r", "x", "h"]:
                print(f"SENDING | {key}")
                arduino.write(key.encode("utf-8"))

                if key == "t":
                    read_auto_routine_lines(arduino, writer, key)
                else:
                    responses = read_available_lines(arduino)

                    if responses:
                        for response in responses:
                            print(response)
                            writer.writerow([
                                datetime.now().isoformat(),
                                key,
                                response
                            ])
                    else:
                        print("No response from Arduino.")
                        writer.writerow([
                            datetime.now().isoformat(),
                            key,
                            ""
                        ])

                file.flush()

            else:
                print("Unknown key. Use A/D/W/S/Q/E/T/R/X/H or ESC.")

    arduino.close()


if __name__ == "__main__":
    main()