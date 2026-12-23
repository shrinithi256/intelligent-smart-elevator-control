import cv2
import serial
import time

# === Connect to Arduino ===
arduino = serial.Serial('COM3', 9600, timeout=1)  # Change COM port as needed
time.sleep(2)
print("Connected to Arduino.")

# === Load pre-trained human detection model ===
hog = cv2.HOGDescriptor()
hog.setSVMDetector(cv2.HOGDescriptor_getDefaultPeopleDetector())

cap = cv2.VideoCapture(0)

while True:
    ret, frame = cap.read()
    if not ret:
        break

    # Detect humans
    boxes, weights = hog.detectMultiScale(frame, winStride=(8, 8))
    
    for (x, y, w, h) in boxes:
        cv2.rectangle(frame, (x, y), (x + w, y + h), (0, 255, 0), 2)

    # === Send detection signal to Arduino ===
    if len(boxes) > 0:
        print("Human Detected → Sending 1 to Arduino")
        arduino.write(b'1')
    else:
        arduino.write(b'0')

    cv2.imshow("Human Detection", frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
