#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define IR_PIN 4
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
String answers[200];
int totalQuestions = 0;
int currentQuestion = 0;

// IR sensor
bool sensorState = false;
bool lastSensorState = false;
unsigned long lastSignalTime = 0;

// Scrolling
unsigned long lastScrollTime = 0;
int scrollIndex = 0;
bool endPause = false;
unsigned long endPauseStart = 0;

bool wifiConnected = false;

// --- State Machine ---
enum DisplayState { SHOW_QUESTION, SHOW_ANSWER };
DisplayState displayState = SHOW_QUESTION;

// Function prototypes
void fetchQuestions();
void parseCSV(String csv);
void loadOfflineQuestions();
void displayTextScrolling(String text, int row);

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
  if (totalQuestions == 0) loadOfflineQuestions();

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

    // --- State Machine ---
    if (displayState == SHOW_QUESTION) {
      displayState = SHOW_ANSWER;
      scrollIndex = 0;
      endPause = false;
      lcd.clear();
    } else if (displayState == SHOW_ANSWER) {
      displayState = SHOW_QUESTION;
      scrollIndex = 0;
      endPause = false;
      lcd.clear();
      currentQuestion++;
      if (currentQuestion >= totalQuestions) currentQuestion = 0;
    }
  }

  lastSensorState = sensorState;

  // --- Display logic ---
  if (displayState == SHOW_QUESTION) {
    displayTextScrolling(questions[currentQuestion], 0);
  } else if (displayState == SHOW_ANSWER) {
    displayTextScrolling(answers[currentQuestion], 1);
  }
}

// --- Scrolling function ---
void displayTextScrolling(String text, int row) {
  unsigned long now = millis();
  if (text.length() <= LCD_COLS) {
    lcd.setCursor(0,row);
    lcd.print("                "); // clear row
    lcd.setCursor(0,row);
    lcd.print(text);
  } else {
    if (!endPause && now - lastScrollTime >= SCROLL_DELAY) {
      lcd.setCursor(0,row);
      lcd.print("                "); // clear row
      if (scrollIndex + LCD_COLS <= text.length()) {
        lcd.setCursor(0,row);
        lcd.print(text.substring(scrollIndex, scrollIndex + LCD_COLS));
        scrollIndex++;
      } else {
        endPause = true;
        endPauseStart = now;
        scrollIndex = 0;
      }
      lastScrollTime = now;
    }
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
      int commaIndex = line.indexOf(',');
      if (commaIndex != -1) {
        questions[index] = line.substring(0, commaIndex);
        answers[index] = line.substring(commaIndex + 1);
      } else {
        questions[index] = line;
        answers[index] = "No Answer";
      }
      index++;
    }
    start = end + 1;
  }
  totalQuestions = index;
}

// --- Offline fallback ---
void loadOfflineQuestions() {
  questions[0]  = "1. What does PLC stand for?"; answers[0]  = "ans: Programmable Logic Controller";
  questions[1]  = "2. Name 3 types of PLC programming languages."; answers[1]  = "ans: Ladder, Function Block, Structured Text";
  questions[2]  = "3. What is a Ladder Diagram in PLC?"; answers[2]  = "ans: Graphical programming method for PLC";
  questions[3]  = "4. What is the function of an I/O module?"; answers[3]  = "ans: Interface between PLC and devices";
  questions[4]  = "5. Define a scan cycle in a PLC."; answers[4]  = "ans: Processes inputs & updates outputs";
  questions[5]  = "6. What is the difference between analog and digital signals?"; answers[5]  = "ans: Analog: continuous, Digital: ON/OFF";
  questions[6]  = "7. What is an HMI in automation?"; answers[6]  = "ans: Human Machine Interface";
  questions[7]  = "8. What is the function of a timer in PLC?"; answers[7]  = "ans: Delay or timer functions";
  questions[8]  = "9. What is a counter in PLC programming?"; answers[8]  = "ans: Counts events or pulses";
  questions[9]  = "10. What is the purpose of a relay output module?"; answers[9]  = "ans: Controls output devices like relays";

  questions[10] = "11. Define set and reset instructions in PLC."; answers[10] = "ans: Set: turn ON, Reset: turn OFF";
  questions[11] = "12. What is the role of a CPU in a PLC?"; answers[11] = "ans: CPU executes PLC program";
  questions[12] = "13. What is a PLC memory address?"; answers[12] = "ans: PLC memory location for variables";
  questions[13] = "14. Explain the function of a rung in ladder logic."; answers[13] = "ans: Rung is a line in ladder logic";
  questions[14] = "15. What is the difference between NO and NC contacts?"; answers[14] = "ans: NO: Normally Open, NC: Normally Closed";
  questions[15] = "16. What is the use of data registers in PLC?"; answers[15] = "ans: Store intermediate data";
  questions[16] = "17. Explain analog input signal scaling."; answers[16] = "ans: Convert analog input to engineering units";
  questions[17] = "18. What is the function of PID control in PLC?"; answers[17] = "ans: Proportional-Integral-Derivative control";
  questions[18] = "19. What communication protocols are used in PLCs?"; answers[18] = "ans: Modbus, Profibus, Ethernet/IP";
  questions[19] = "20. What are safety PLCs and where are they used?"; answers[19] = "ans: Critical application PLCs with safety features";

  questions[20] = "21. What is a digital input module?"; answers[20] = "ans: Detects ON/OFF signals from devices";
  questions[21] = "22. Define a PLC scan time."; answers[21] = "ans: Time PLC takes to read inputs, execute program, update outputs";
  questions[22] = "23. What is a relay output in PLC?"; answers[22] = "ans: Controls external devices by switching voltage";
  questions[23] = "24. Name a PLC manufacturer."; answers[23] = "ans: Siemens, Allen-Bradley, Schneider Electric";
  questions[24] = "25. What is a ladder logic symbol for NO contact?"; answers[24] = "ans: Normally Open contact symbol";
  questions[25] = "26. What is a ladder logic symbol for NC contact?"; answers[25] = "ans: Normally Closed contact symbol";
  questions[26] = "27. Define function block in PLC."; answers[26] = "ans: Pre-programmed logic for specific tasks";
  questions[27] = "28. What is a structured text in PLC?"; answers[27] = "ans: High-level text programming language for PLC";
  questions[28] = "29. What is a timer ON (TON) in PLC?"; answers[28] = "ans: Turns on output after preset time delay";
  questions[29] = "30. What is a timer OFF (TOF) in PLC?"; answers[29] = "ans: Turns off output after preset time delay";

  questions[30] = "31. Define a counter UP in PLC."; answers[30] = "ans: Counts up events until preset value";
  questions[31] = "32. Define a counter DOWN in PLC."; answers[31] = "ans: Counts down events from preset value";
  questions[32] = "33. What is ladder logic rung?"; answers[32] = "ans: Horizontal line of logic in ladder diagram";
  questions[33] = "34. What is a PLC I/O scan?"; answers[33] = "ans: PLC reads inputs and updates outputs periodically";
  questions[34] = "35. What is a PLC analog output module?"; answers[34] = "ans: Sends variable voltage/current to devices";
  questions[35] = "36. What is HMI used for?"; answers[35] = "ans: User interface to monitor and control PLC";
  questions[36] = "37. Define a PLC program cycle."; answers[36] = "ans: Sequence of input read, logic execution, output update";
  questions[37] = "38. What is a PLC memory?"; answers[37] = "ans: Stores program, variables, and data registers";
  questions[38] = "39. Define PLC ladder logic scan."; answers[38] = "ans: Program executed rung by rung repeatedly";
  questions[39] = "40. What is a PLC backup battery?"; answers[39] = "ans: Maintains memory when power is off";

  questions[40] = "41. What is a safety relay in PLC system?"; answers[40] = "ans: Ensures safe operation of critical devices";
  questions[41] = "42. What is Modbus protocol?"; answers[41] = "ans: Communication protocol between PLCs and devices";
  questions[42] = "43. What is Profibus?"; answers[42] = "ans: Industrial network protocol for automation";
  questions[43] = "44. What is a PLC watchdog timer?"; answers[43] = "ans: Detects program failures and triggers safety action";
  questions[44] = "45. Define scan cycle time optimization."; answers[44] = "ans: Reducing PLC program execution time";
  questions[45] = "46. What is an Ethernet/IP in PLC?"; answers[45] = "ans: Industrial Ethernet protocol for data exchange";
  questions[46] = "47. What is PLC program overwrite?"; answers[46] = "ans: Replacing existing PLC program with new one";
  questions[47] = "48. Define PLC analog input scaling."; answers[47] = "ans: Mapping sensor voltage to engineering units";
  questions[48] = "49. What is a PLC CPU module?"; answers[48] = "ans: Executes program and manages I/O operations";
  questions[49] = "50. What is PLC memory retention?"; answers[49] = "ans: Ability to preserve data when power is off";

  totalQuestions = 50;
}
