import cv2
import time
import requests

from ultralytics import YOLO

# ====================================
# CONFIG
# ====================================

STREAM_URL = "rtsp://localhost:8554/hnaa401"

API_URL = "http://localhost:3000/ai/detect"

ROOM_ID = "97084944-7d6b-4d04-8bf4-4d0eeadc63b8"

DETECT_INTERVAL = 3

CONFIDENCE = 0.4

# ====================================
# YOLO
# ====================================

model = YOLO(
    "yolov8n.pt"
)

# ====================================
# CAMERA
# ====================================

def create_camera():

    cap = cv2.VideoCapture(
        STREAM_URL,
        cv2.CAP_FFMPEG
    )

    cap.set(
        cv2.CAP_PROP_BUFFERSIZE,
        1
    )

    return cap

cap = create_camera()

# ====================================

last_detect = 0

last_people_count = -1

people_count = 0

print("AI STARTED")

# ====================================

while True:

    # ================================
    # READ FRAME
    # ================================

    ret, frame = cap.read()

    # ================================
    # RECONNECT CAMERA
    # ================================

    if not ret:

        print(
            "NO FRAME"
        )

        cap.release()

        time.sleep(2)

        print(
            "RECONNECT CAMERA..."
        )

        cap = create_camera()

        continue

    # ================================
    # RESIZE
    # ================================

    frame = cv2.resize(

        frame,

        (640, 480)
    )

    now = time.time()

    # ================================
    # DETECT
    # ================================

    if now - last_detect >= DETECT_INTERVAL:

        # ============================
        # YOLO
        # ============================

        results = model.predict(

            frame,

            conf=CONFIDENCE,

            classes=[0],

            verbose=False
        )

        people_count = 0

        # ============================
        # COUNT PEOPLE
        # ============================

        for r in results:

            for box in r.boxes:

                people_count += 1

                # ====================
                # DRAW BOX
                # ====================

                x1, y1, x2, y2 = map(

                    int,

                    box.xyxy[0]
                )

                cv2.rectangle(

                    frame,

                    (x1, y1),

                    (x2, y2),

                    (0, 255, 0),

                    2
                )

        # ============================
        # ANTI SPAM
        # ============================

        if people_count != last_people_count:

            print("================")

            print(
                "PEOPLE:",
                people_count
            )

            payload = {

                "roomId": ROOM_ID,

                "count": people_count
            }

            # ========================
            # SEND API
            # ========================

            try:

                response = requests.post(

                    API_URL,

                    json=payload,

                    timeout=10
                )

                print(
                    "STATUS:",
                    response.status_code
                )

                try:

                    print(
                        response.json()
                    )

                except:

                    print(
                        response.text
                    )

            except Exception as e:

                print(
                    "API ERROR"
                )

                print(e)

            print("================")

            last_people_count = people_count

        last_detect = now

    # ================================
    # UI
    # ================================

    cv2.putText(

        frame,

        f"People: {people_count}",

        (20, 50),

        cv2.FONT_HERSHEY_SIMPLEX,

        1,

        (0, 0, 255),

        2
    )

    cv2.imshow(

        "AI ROOM COUNTER",

        frame
    )

    # ================================
    # EXIT
    # ================================

    if cv2.waitKey(1) == ord("q"):

        break

# ====================================

cap.release()

cv2.destroyAllWindows()