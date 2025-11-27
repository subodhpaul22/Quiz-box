#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define IR_PIN 2
#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#define SCROLL_DELAY 350
#define END_SCROLL_DELAY 1000
#define SENSOR_DEBOUNCE 500

const char* ssid = "SUBODH";
const char* password = "12345678";
const char* sheetURL = "https://docs.google.com/spreadsheets/d/e/2PACX-1vRHdl0dUnlpfNhmD9dutsP0bCW69A4MkbCiucPyF1-NROaAXf9lpmz0Y_ZIzHQZku_V70AiQK5rNhtp/pub?output=csv";

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

String questions[200];
int totalQuestions = 0;
int currentQuestion = 0;

bool sensorState = false;
bool lastSensorState = false;
unsigned long lastSignalTime = 0;

// For non-blocking scrolling
unsigned long lastScrollTime = 0;
int scrollIndex = 0;
bool endPause = false;
unsigned long endPauseStart = 0;

bool wifiConnected = false;

void fetchQuestions();
void parseCSV(String csv);

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);

  lcd.init();
  lcd.backlight();

  // Wi-Fi connection
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    lcd.clear();
    lcd.print("WiFi Connected!");
    delay(1000);
  } else {
    lcd.clear();
    lcd.print("Offline Mode");
    delay(1000);
  }

  // Load questions
  if (wifiConnected) fetchQuestions();

  // Offline fallback
  if (totalQuestions == 0) {
    Serial.println("Loading offline PLC questions...");
    questions[0]  = "1. What does PLC stand for?";
    questions[1]  = "2. Name 3 types of PLC programming languages.";
    questions[2]  = "3. What is a Ladder Diagram in PLC?";
    questions[3]  = "4. What is the function of an I/O module?";
    questions[4]  = "5. Define a scan cycle in a PLC.";
    questions[5]  = "6. What is the difference between analog and digital signals?";
    questions[6]  = "7. What is an HMI in automation?";
    questions[7]  = "8. What is the function of a timer in PLC?";
    questions[8]  = "9. What is a counter in PLC programming?";
    questions[9]  = "10. What is the purpose of a relay output module?";
    questions[10] = "11. Define set and reset instructions in PLC.";
    questions[11] = "12. What is the role of a CPU in a PLC?";
    questions[12] = "13. What is a PLC memory address?";
    questions[13] = "14. Explain the function of a rung in ladder logic.";
    questions[14] = "15. What is the difference between NO and NC contacts?";
    questions[15] = "16. What is the use of data registers in PLC?";
    questions[16] = "17. Explain analog input signal scaling.";
    questions[17] = "18. What is the function of PID control in PLC?";
    questions[18] = "19. What communication protocols are used in PLCs?";
    questions[19] = "20. What are safety PLCs and where are they used?";
    totalQuestions = 20;
  }

  lcd.clear();
  lcd.print("Ready...");
  delay(500);
  lcd.clear();
}

void loop() {
  unsigned long now = millis();
  sensorState = digitalRead(IR_PIN) == HIGH;

  // --- Detect sensor trigger ---
  if (sensorState && !lastSensorState && (now - lastSignalTime > SENSOR_DEBOUNCE)) {
    lastSignalTime = now;

    // Move to next question
    currentQuestion++;
    if (currentQuestion >= totalQuestions) currentQuestion = 0;

    // Reset scrolling
    scrollIndex = 0;
    endPause = false;
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Next Question...");
    delay(500);
    lcd.clear();
  }

  lastSensorState = sensorState;

  // --- Handle scrolling ---
  String question = questions[currentQuestion];
  if (question.length() <= LCD_COLS) {
    // Short question, just display and repeat 1s delay
    if (!endPause) {
      lcd.setCursor(0,0);
      lcd.print(question);
      endPauseStart = now;
      endPause = true;
    } else if (now - endPauseStart >= END_SCROLL_DELAY) {
      endPause = false;
    }
  } else {
    // Long question scrolling
    if (!endPause && now - lastScrollTime >= SCROLL_DELAY) {
      if (scrollIndex + LCD_COLS <= question.length()) {
        lcd.setCursor(0,0);
        lcd.print(question.substring(scrollIndex, scrollIndex + LCD_COLS));
        scrollIndex++;
      } else {
        // End of scroll reached
        endPause = true;
        endPauseStart = now;
        scrollIndex = 0; // reset to start for next loop
      }
      lastScrollTime = now;
    }

    // Handle end pause
    if (endPause && now - endPauseStart >= END_SCROLL_DELAY) {
      endPause = false;
    }
  }
}

// --- Fetch questions from Google Sheets ---
void fetchQuestions() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(sheetURL);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      parseCSV(payload);
      Serial.print("Loaded ");
      Serial.print(totalQuestions);
      Serial.println(" questions from Google Sheets");
    } else {
      Serial.print("Failed to fetch, HTTP code: ");
      Serial.println(httpCode);
    }
    http.end();
  }
}

// --- Parse CSV ---
void parseCSV(String csv) {
  int start = 0;
  int index = 0;
  while (start < csv.length() && index < 200) {
    int end = csv.indexOf('\n', start);
    if (end == -1) end = csv.length();
    String line = csv.substring(start, end);
    line.trim();
    if (line.length() > 0) {
      questions[index] = line;
      index++;
    }
    start = end + 1;
  }
  totalQuestions = index;
}
