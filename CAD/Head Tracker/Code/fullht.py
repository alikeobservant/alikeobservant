import cv2
import serial
import time
import os


# ============================================================
# SETTINGS
# ============================================================

PORT = "COM5"
BAUD = 9600

CAMERA_INDEX = 0

MODEL = "face_detection_yunet_2023mar.onnx"


# ============================================================
# SERVO SETTINGS
# ============================================================

pan = 90.0
tilt = 90.0

PAN_MIN = 25
PAN_MAX = 155

TILT_MIN = 30
TILT_MAX = 150


# ============================================================
# DIRECTION
# ============================================================

# If horizontal motion is backwards, change 1 to -1
PAN_SIGN = 1

# If vertical motion is backwards, change 1 to -1
TILT_SIGN = -1


# ============================================================
# TRACKING SETTINGS
# ============================================================

# Higher = stronger/faster tracking
PAN_GAIN = 0.010
TILT_GAIN = 0.014

# Pixels around center where we don't move
DEADZONE_X = 30
DEADZONE_Y = 25

# 0.1 = very smooth/slower
# 0.5 = faster/more responsive
SMOOTHING = 0.3

# Maximum change in servo angle each update
MAX_STEP = 3.0

# Seconds between commands
SEND_INTERVAL = 0.025

# Minimum confidence for a face detection
CONFIDENCE_THRESHOLD = 0.85


# ============================================================
# CHECK MODEL FILE
# ============================================================

if not os.path.exists(MODEL):
    print()
    print("ERROR: YuNet model file not found.")
    print()
    print("Put this file in the same folder as this Python script:")
    print()
    print("face_detection_yunet_2023mar.onnx")
    print()
    raise SystemExit


# ============================================================
# ARDUINO
# ============================================================

print("Connecting to Arduino...")

arduino = serial.Serial(
    PORT,
    BAUD,
    timeout=0.1
)

time.sleep(2)

# Clear old serial data
arduino.reset_input_buffer()
arduino.reset_output_buffer()

print("Arduino connected.")


# ============================================================
# CAMERA
# ============================================================

cap = cv2.VideoCapture(
    CAMERA_INDEX,
    cv2.CAP_DSHOW
)

cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

if not cap.isOpened():
    print("Could not open camera.")
    arduino.close()
    raise SystemExit


# ============================================================
# YUNET FACE DETECTOR
# ============================================================

detector = cv2.FaceDetectorYN.create(
    MODEL,
    "",
    (640, 480),
    CONFIDENCE_THRESHOLD,
    0.3,
    5000
)


# ============================================================
# TRACKING STATE
# ============================================================

smooth_x = None
smooth_y = None

last_send = 0

last_face_x = None
last_face_y = None

frames_without_face = 0

MAX_MISSING_FRAMES = 15


# ============================================================
# MAIN LOOP
# ============================================================

while True:

    ret, frame = cap.read()

    if not ret:
        print("Camera frame failed.")
        break


    # Mirror image
    frame = cv2.flip(frame, 1)

    height, width, _ = frame.shape

    center_x = width // 2
    center_y = height // 2


    # YuNet needs correct frame size
    detector.setInputSize((width, height))


    # ========================================================
    # DETECT FACES
    # ========================================================

    _, faces = detector.detect(frame)


    chosen_face = None


    if faces is not None and len(faces) > 0:

        valid_faces = []

        for face in faces:

            confidence = float(face[-1])

            if confidence >= CONFIDENCE_THRESHOLD:
                valid_faces.append(face)


        # ====================================================
        # TARGET SELECTION
        # ====================================================

        if len(valid_faces) > 0:

            if last_face_x is not None:

                # Prefer face closest to previous target
                # This prevents jumping between people
                def target_distance(face):

                    x = face[0]
                    y = face[1]
                    w = face[2]
                    h = face[3]

                    fx = x + w / 2
                    fy = y + h / 2

                    return (
                        (fx - last_face_x) ** 2 +
                        (fy - last_face_y) ** 2
                    )

                chosen_face = min(
                    valid_faces,
                    key=target_distance
                )

            else:

                # No existing target:
                # choose largest face = usually closest person
                chosen_face = max(
                    valid_faces,
                    key=lambda f: f[2] * f[3]
                )


    # ========================================================
    # FACE FOUND
    # ========================================================

    if chosen_face is not None:

        frames_without_face = 0

        x = int(chosen_face[0])
        y = int(chosen_face[1])
        w = int(chosen_face[2])
        h = int(chosen_face[3])

        confidence = float(chosen_face[-1])


        raw_x = x + w // 2
        raw_y = y + h // 2


        last_face_x = raw_x
        last_face_y = raw_y


        # ====================================================
        # SMOOTH FACE POSITION
        # ====================================================

        if smooth_x is None:

            smooth_x = raw_x
            smooth_y = raw_y

        else:

            smooth_x = (
                SMOOTHING * raw_x +
                (1.0 - SMOOTHING) * smooth_x
            )

            smooth_y = (
                SMOOTHING * raw_y +
                (1.0 - SMOOTHING) * smooth_y
            )


        # ====================================================
        # ERROR FROM CAMERA CENTER
        # ====================================================

        error_x = smooth_x - center_x
        error_y = smooth_y - center_y


        # ====================================================
        # PAN
        # ====================================================

        if abs(error_x) > DEADZONE_X:

            pan_change = (
                error_x *
                PAN_GAIN *
                PAN_SIGN
            )

            pan_change = max(
                -MAX_STEP,
                min(MAX_STEP, pan_change)
            )

            pan += pan_change


        # ====================================================
        # TILT
        # ====================================================

        if abs(error_y) > DEADZONE_Y:

            tilt_change = (
                error_y *
                TILT_GAIN *
                TILT_SIGN
            )

            tilt_change = max(
                -MAX_STEP,
                min(MAX_STEP, tilt_change)
            )

            tilt += tilt_change


        # ====================================================
        # LIMIT SERVOS
        # ====================================================

        pan = max(
            PAN_MIN,
            min(PAN_MAX, pan)
        )

        tilt = max(
            TILT_MIN,
            min(TILT_MAX, tilt)
        )


        # ====================================================
        # SEND TO ARDUINO
        # ====================================================

        now = time.time()

        if now - last_send >= SEND_INTERVAL:

            command = f"{int(pan)},{int(tilt)}\n"

            arduino.write(
                command.encode()
            )

            last_send = now


        # ====================================================
        # DRAW DETECTION
        # ====================================================

        cv2.rectangle(
            frame,
            (x, y),
            (x + w, y + h),
            (0, 255, 0),
            2
        )

        cv2.circle(
            frame,
            (int(smooth_x), int(smooth_y)),
            6,
            (0, 0, 255),
            -1
        )

        cv2.line(
            frame,
            (center_x, center_y),
            (int(smooth_x), int(smooth_y)),
            (0, 255, 255),
            2
        )

        cv2.putText(
            frame,
            f"FACE {confidence:.2f}",
            (x, max(25, y - 10)),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.6,
            (0, 255, 0),
            2
        )


    # ========================================================
    # NO FACE FOUND
    # ========================================================

    else:

        frames_without_face += 1

        cv2.putText(
            frame,
            "SEARCHING...",
            (20, 40),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.8,
            (0, 0, 255),
            2
        )


        # After losing target long enough,
        # allow a completely new person to be selected
        if frames_without_face > MAX_MISSING_FRAMES:

            last_face_x = None
            last_face_y = None

            smooth_x = None
            smooth_y = None


    # ========================================================
    # DRAW CENTER
    # ========================================================

    cv2.circle(
        frame,
        (center_x, center_y),
        5,
        (255, 0, 0),
        -1
    )


    cv2.rectangle(
        frame,

        (
            center_x - DEADZONE_X,
            center_y - DEADZONE_Y
        ),

        (
            center_x + DEADZONE_X,
            center_y + DEADZONE_Y
        ),

        (255, 0, 0),
        1
    )


    cv2.putText(
        frame,
        f"PAN {int(pan)}   TILT {int(tilt)}",
        (20, height - 20),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.6,
        (255, 255, 255),
        2
    )


    # ========================================================
    # DISPLAY
    # ========================================================

    cv2.imshow(
        "Camera Head Tracker",
        frame
    )


    key = cv2.waitKey(1) & 0xFF

    if key == ord("q"):
        break


# ============================================================
# CLEANUP
# ============================================================

cap.release()
cv2.destroyAllWindows()
arduino.close()