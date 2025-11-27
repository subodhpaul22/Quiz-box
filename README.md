🎓 Smart Quiz Box using ESP32

An interactive Question & Answer Display System built with ESP32 and LCD.

📌 Project Overview

Smart Quiz Box is an educational device that displays quiz questions and answers on a 16x2 I2C LCD using an ESP32 microcontroller. Users can press a button or trigger an IR sensor to view questions. After a delay, the correct answer is automatically shown. The system supports offline and upgradable online modes.

🧠 Features

✔ Displays Quiz Questions & Answers
✔ Works with Button or IR Sensor
✔ Auto-scroll for long text
✔ Portable USB Power (5V)
✔ Offline Storage + Optional Wi-Fi Update
✔ Can be used for any subject (GK, Electrical, Science, Programming, etc.)

🛠️ Hardware Requirements
Component	Qty	Description
ESP32 Dev Board	1	Microcontroller
LCD 16x2 (I2C)	1	Display
IR Sensor / Push Button	1	Input
Jumper Wires	Few	Connections
USB 5V	1	Power Supply
🔌 Circuit Diagram (Simple)
ESP32 → LCD (I2C)
3.3V → VCC
GND → GND
GPIO 22 → SCL
GPIO 21 → SDA

ESP32 → IR Sensor/Button
GPIO 14 → Output from IR/Button


Adjust pins if needed in code.

📍 How It Works

ESP32 stores multiple questions and answers.

When a button/IR is triggered, a question appears on the LCD.

After a few seconds, the correct answer is displayed.

Next press loads the next question.

Optional Wi-Fi mode can update questions remotely.

🚀 Applications

School/College Quiz

Training Center Learning Tool

Job Preparation Practice

General Knowledge Box

Educational Game Device

🌟 Future Enhancements

🔧 Web Dashboard for Adding Questions
🎤 Voice Question Reading (TTS)
📱 Mobile App Control
🔔 Buzzer + Scoreboard System

📎 Contributing

Pull requests and feature suggestions are welcome!

📜 License

This project is free to use for educational purposes.
You may modify, distribute, or improve with proper credit.
