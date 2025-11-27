#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define IR_PIN 4
#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#define SCROLL_DELAY 350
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

bool wifiConnected = false;

// --- State machine ---
enum QState { SHOW_QUESTION_ONLY, SHOW_QA };
QState qState = SHOW_QUESTION_ONLY;

// Function prototypes
void fetchQuestions();
void parseCSV(String csv);
void loadOfflineQuestions();
void displayTextScrolling(String text1, String text2);

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);

  lcd.init();
  lcd.backlight();

  // --- Power on splash ---
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Quiz Box Powered");
  lcd.setCursor(0,1);
  lcd.print("by SLRC");
  delay(3000);
  lcd.clear();

  // Wi-Fi connection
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
    lcd.clear();
  } else {
    lcd.clear();
    lcd.print("Offline Mode");
    delay(1000);
    lcd.clear();
  }

  // Load questions
  if (wifiConnected) fetchQuestions();

  // Offline fallback
  if (totalQuestions == 0) loadOfflineQuestions();

  // Show first question only
  scrollIndex = 0;
  displayTextScrolling(questions[currentQuestion], "");
}

void loop() {
  unsigned long now = millis();
  sensorState = digitalRead(IR_PIN) == HIGH;

  // --- Detect sensor trigger ---
  if (sensorState && !lastSensorState && (now - lastSignalTime > SENSOR_DEBOUNCE)) {
    lastSignalTime = now;

    if (qState == SHOW_QUESTION_ONLY) {
      // IR trigger → show answer as well
      qState = SHOW_QA;
      scrollIndex = 0;
      lcd.clear();
    } else {
      // IR trigger → next question only
      currentQuestion++;
      if (currentQuestion >= totalQuestions) currentQuestion = 0;
      qState = SHOW_QUESTION_ONLY;
      scrollIndex = 0;
      lcd.clear();
    }
  }

  lastSensorState = sensorState;

  // --- Display logic ---
  if (qState == SHOW_QUESTION_ONLY) {
    displayTextScrolling(questions[currentQuestion], ""); // Line 2 empty
  } else {
    displayTextScrolling(questions[currentQuestion], answers[currentQuestion]);
  }
}

// --- Scrolling function for 2 lines ---
void displayTextScrolling(String text1, String text2) {
  unsigned long now = millis();
  if (now - lastScrollTime < SCROLL_DELAY) return;
  lastScrollTime = now;

  lcd.clear();

  // Line 1
  if (text1.length() <= LCD_COLS) {
    lcd.setCursor(0,0);
    lcd.print(text1);
  } else {
    int end1 = scrollIndex + LCD_COLS;
    if (end1 > text1.length()) end1 = text1.length();
    lcd.setCursor(0,0);
    lcd.print(text1.substring(scrollIndex, end1));
  }

  // Line 2
  if (text2.length() <= LCD_COLS) {
    lcd.setCursor(0,1);
    lcd.print(text2);
  } else {
    int end2 = scrollIndex + LCD_COLS;
    if (end2 > text2.length()) end2 = text2.length();
    lcd.setCursor(0,1);
    lcd.print(text2.substring(scrollIndex, end2));
  }

  // Increase scroll index
  scrollIndex++;
  int maxLen = max(text1.length(), text2.length());
  if (scrollIndex > max(0, maxLen - LCD_COLS)) scrollIndex = 0; // loop scrolling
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
questions[0] = "1. What does PLC stand for?"; answers[0] = "ans: Programmable Logic Controller";
questions[1] = "2. What is HMI used for?"; answers[1] = "ans: User interface to monitor and control PLC";
questions[2] = "3. Name 3 types of PLC programming languages."; answers[2] = "ans: Ladder, Function Block, Structured Text";
questions[3] = "4. What is a Ladder Diagram in PLC?"; answers[3] = "ans: Graphical programming method for PLC";
questions[4] = "5. What is the function of an I/O module?"; answers[4] = "ans: Interface between PLC and field devices";
questions[5] = "6. Define a scan cycle in a PLC."; answers[5] = "ans: Process of reading inputs, executing program, updating outputs";
questions[6] = "7. What is the difference between analog and digital signals?"; answers[6] = "ans: Analog: continuous, Digital: discrete ON/OFF";
questions[7] = "8. What is the function of a timer in PLC?"; answers[7] = "ans: To create time delays in control logic";
questions[8] = "9. What is a counter in PLC programming?"; answers[8] = "ans: Counts events or pulses to trigger actions";
questions[9] = "10. What is the purpose of a relay output module?"; answers[9] = "ans: Controls output devices like contactors and relays";

questions[10] = "11. What is the principle of operation of a 3-phase induction motor?"; answers[10] = "ans: Rotating magnetic field induces current in rotor";
questions[11] = "12. Why is a capacitor used in a single-phase induction motor?"; answers[11] = "ans: To create phase shift for starting torque";
questions[12] = "13. What is slip in an induction motor?"; answers[12] = "ans: Difference between synchronous and actual speed";
questions[13] = "14. What is the function of a starter for an induction motor?"; answers[13] = "ans: To limit high starting current";
questions[14] = "15. What are the main differences between a DC motor and an AC motor?"; answers[14] = "ans: DC: commutator, AC: rotating magnetic field";
questions[15] = "16. What is the purpose of the commutator in a DC machine?"; answers[15] = "ans: To reverse current direction in armature";
questions[16] = "17. How can the speed of a DC shunt motor be controlled?"; answers[16] = "ans: By varying armature voltage or field flux";
questions[17] = "18. What is a synchronous motor?"; answers[17] = "ans: Motor that runs at constant synchronous speed";
questions[18] = "19. What is a transformer?"; answers[18] = "ans: Static device for transferring electrical energy";
questions[19] = "20. What are the main losses in a transformer?"; answers[19] = "ans: Copper losses and iron losses";

questions[20] = "21. What are the common voltage levels for transmission in India?"; answers[20] = "ans: 132kV, 220kV, 400kV";
questions[21] = "22. What is a busbar in an electrical substation?"; answers[21] = "ans: Conductor for collecting and distributing power";
questions[22] = "23. What is the function of a circuit breaker?"; answers[22] = "ans: To interrupt fault currents automatically";
questions[23] = "24. What is the difference between a circuit breaker and an isolator?"; answers[23] = "ans: CB breaks fault current, isolator provides visible break";
questions[24] = "25. What is the purpose of a lightning arrester?"; answers[24] = "ans: To protect equipment from lightning surges";
questions[25] = "26. What is a relay in protection system?"; answers[25] = "ans: Device that detects faults and initiates trip signal";
questions[26] = "27. What is the function of an earth pit?"; answers[26] = "ans: To provide safe path for fault current to ground";
questions[27] = "28. What is the difference between earthing and grounding?"; answers[27] = "ans: Earthing for safety, grounding for system reference";
questions[28] = "29. What is a capacitor bank used for?"; answers[28] = "ans: To improve power factor in electrical systems";
questions[29] = "30. What is the purpose of a current transformer?"; answers[29] = "ans: To step down current for measurement and protection";

questions[30] = "31. State Ohm's Law."; answers[30] = "ans: V = I × R";
questions[31] = "32. What is the difference between AC and DC?"; answers[31] = "ans: AC changes direction, DC flows one direction";
questions[32] = "33. What is power factor?"; answers[32] = "ans: Ratio of real power to apparent power";
questions[33] = "34. What is the formula for electrical power in DC circuit?"; answers[33] = "ans: P = V × I";
questions[34] = "35. What is the formula for 3-phase power?"; answers[34] = "ans: P = √3 × V × I × pf";
questions[35] = "36. What is Kirchhoff's Current Law?"; answers[35] = "ans: Sum of currents at a node equals zero";
questions[36] = "37. What is Kirchhoff's Voltage Law?"; answers[36] = "ans: Sum of voltages in a closed loop equals zero";
questions[37] = "38. What is the unit of electrical energy?"; answers[37] = "ans: kilowatt-hour (kWh)";
questions[38] = "39. What is the purpose of a fuse?"; answers[38] = "ans: To protect circuit from overcurrent by melting";
questions[39] = "40. What is the difference between a fuse and a circuit breaker?"; answers[39] = "ans: Fuse melts, CB can be reset after fault";

questions[40] = "41. What is a sensor?"; answers[40] = "ans: Device that detects physical quantity and converts to signal";
questions[41] = "42. What is an actuator?"; answers[41] = "ans: Device that converts control signal to physical action";
questions[42] = "43. Name different types of sensors."; answers[42] = "ans: Proximity, temperature, pressure, limit switch";
questions[43] = "44. What is a limit switch?"; answers[43] = "ans: Switch operated by motion of machine part";
questions[44] = "45. What is a proximity sensor?"; answers[44] = "ans: Sensor that detects objects without physical contact";
questions[45] = "46. What is a photoelectric sensor?"; answers[45] = "ans: Uses light beam to detect objects";
questions[46] = "47. What is a solenoid valve?"; answers[46] = "ans: Electrically operated valve for fluid control";
questions[47] = "48. What is a contactor?"; answers[47] = "ans: Electrically controlled switch for high power circuits";
questions[48] = "49. What is the difference between contactor and relay?"; answers[48] = "ans: Contactor for high current, relay for low current";
questions[49] = "50. What is a VFD?"; answers[49] = "ans: Variable Frequency Drive for motor speed control";

questions[50] = "51. What is SCADA?"; answers[50] = "ans: Supervisory Control And Data Acquisition system";
questions[51] = "52. What is DCS?"; answers[51] = "ans: Distributed Control System";
questions[52] = "53. What is the purpose of a control panel?"; answers[52] = "ans: To house and protect control components";
questions[53] = "54. What are the main components in a control panel?"; answers[53] = "ans: MCB, contactor, relay, PLC, terminals";
questions[54] = "55. What is a motor control center?"; answers[54] = "ans: Assembly for controlling multiple motors";
questions[55] = "56. What is a push button?"; answers[55] = "ans: Manual control device for starting/stopping equipment";
questions[56] = "57. What is a selector switch?"; answers[56] = "ans: Switch for selecting between different modes";
questions[57] = "58. What is a pilot lamp?"; answers[57] = "ans: Indicator light for showing equipment status";
questions[58] = "59. What is an emergency stop button?"; answers[58] = "ans: Safety device for immediate machine shutdown";
questions[59] = "60. What are electrical drawings?"; answers[59] = "ans: Diagrams showing electrical connections and layout";

questions[60] = "61. What is a multimeter?"; answers[60] = "ans: Instrument for measuring voltage, current, resistance";
questions[61] = "62. What is a clamp meter?"; answers[61] = "ans: Meter that measures current without circuit break";
questions[62] = "63. What is a megger?"; answers[62] = "ans: Instrument for measuring insulation resistance";
questions[63] = "64. What is a thermocouple?"; answers[63] = "ans: Temperature sensor using Seebeck effect";
questions[64] = "65. What is RTD?"; answers[64] = "ans: Resistance Temperature Detector";
questions[65] = "66. What is a pressure transmitter?"; answers[65] = "ans: Converts pressure to electrical signal";
questions[66] = "67. What is a flow meter?"; answers[66] = "ans: Device for measuring flow rate of fluids";
questions[67] = "68. What is a level sensor?"; answers[67] = "ans: Detects level of liquids or solids in container";
questions[68] = "69. What is a tachometer?"; answers[68] = "ans: Instrument for measuring rotational speed";
questions[69] = "70. What is a vibration sensor?"; answers[69] = "ans: Detects mechanical vibration in machines";

questions[70] = "71. What is a diode?"; answers[70] = "ans: Semiconductor device that allows current one direction";
questions[71] = "72. What is a thyristor?"; answers[71] = "ans: Semiconductor switch for power control";
questions[72] = "73. What is a transistor?"; answers[72] = "ans: Semiconductor device for switching and amplification";
questions[73] = "74. What is a rectifier?"; answers[73] = "ans: Circuit that converts AC to DC";
questions[74] = "75. What is an inverter?"; answers[74] = "ans: Converts DC to AC";
questions[75] = "76. What is a converter?"; answers[75] = "ans: Device for converting electrical power from one form to another";
questions[76] = "77. What is a chopper?"; answers[76] = "ans: DC to DC converter";
questions[77] = "78. What is a UPS?"; answers[77] = "ans: Uninterruptible Power Supply";
questions[78] = "79. What is SMPS?"; answers[78] = "ans: Switch Mode Power Supply";
questions[79] = "80. What is a battery charger?"; answers[79] = "ans: Converts AC to DC for charging batteries";

questions[80] = "81. What is PPE?"; answers[80] = "ans: Personal Protective Equipment";
questions[81] = "82. What is LOTO?"; answers[81] = "ans: Lock Out Tag Out safety procedure";
questions[82] = "83. What is first aid for electric shock?"; answers[82] = "ans: Switch off power, call medical help, do CPR if trained";
questions[83] = "84. What is fire extinguisher classification?"; answers[83] = "ans: A, B, C, D for different fire types";
questions[84] = "85. What is electrical safety?"; answers[84] = "ans: Practices to prevent electrical accidents";
questions[85] = "86. What is IE Rules?"; answers[85] = "ans: Indian Electricity Rules for safety";
questions[86] = "87. What is ISI mark?"; answers[86] = "ans: Indian Standards Institute quality mark";
questions[87] = "88. What is BIS?"; answers[87] = "ans: Bureau of Indian Standards";
questions[88] = "89. What is CE marking?"; answers[88] = "ans: European conformity mark for products";
questions[89] = "90. What is ISO?"; answers[89] = "ans: International Organization for Standardization";

questions[90] = "91. What is a resistor?"; answers[90] = "ans: Component that opposes current flow";
questions[91] = "92. What is a capacitor?"; answers[91] = "ans: Stores electrical energy in electric field";
questions[92] = "93. What is an inductor?"; answers[92] = "ans: Stores energy in magnetic field";
questions[93] = "94. What is a transformer?"; answers[93] = "ans: Transfers energy between circuits electromagnetically";
questions[94] = "95. What is a circuit breaker?"; answers[94] = "ans: Automatic protection device for overcurrent";
questions[95] = "96. What is a relay?"; answers[95] = "ans: Electromagnetic switch";
questions[96] = "97. What is a contactor?"; answers[96] = "ans: Heavy-duty relay for motor control";
questions[97] = "98. What is a timer relay?"; answers[97] = "ans: Relay with built-in time delay function";
questions[98] = "99. What is a thermal overload relay?"; answers[98] = "ans: Protects motor from overload by detecting heat";
questions[99] = "100. What is a potentiometer?"; answers[99] = "ans: Variable resistor for voltage division";

questions[100] = "101. What is PID control in PLC?"; answers[100] = "ans: Proportional Integral Derivative control algorithm";
questions[101] = "102. What is a function block in PLC?"; answers[101] = "ans: Pre-programmed logic for specific tasks";
questions[102] = "103. What is structured text in PLC?"; answers[102] = "ans: High-level text programming language for PLC";
questions[103] = "104. What is a data register in PLC?"; answers[103] = "ans: Memory location for storing numerical data";
questions[104] = "105. What is analog input scaling?"; answers[104] = "ans: Converting raw analog value to engineering units";
questions[105] = "106. What is Modbus protocol?"; answers[105] = "ans: Serial communication protocol for industrial devices";
questions[106] = "107. What is Profibus?"; answers[106] = "ans: Fieldbus communication protocol";
questions[107] = "108. What is Ethernet/IP?"; answers[107] = "ans: Industrial Ethernet protocol";
questions[108] = "109. What is a safety PLC?"; answers[108] = "ans: PLC with built-in safety functions for critical applications";
questions[109] = "110. What is PLC redundancy?"; answers[109] = "ans: Backup system for continuous operation";

questions[110] = "111. What is DOL starter?"; answers[110] = "ans: Direct On Line starter for motors";
questions[111] = "112. What is star-delta starter?"; answers[111] = "ans: Starter that reduces starting current";
questions[112] = "113. What is auto-transformer starter?"; answers[112] = "ans: Uses transformer to reduce starting voltage";
questions[113] = "114. What is soft starter?"; answers[113] = "ans: Electronic device for smooth motor starting";
questions[114] = "115. What is VFD working principle?"; answers[114] = "ans: Controls motor speed by varying frequency and voltage";
questions[115] = "116. What is motor braking?"; answers[115] = "ans: Methods to stop motor quickly";
questions[116] = "117. What is regenerative braking?"; answers[116] = "ans: Motor acts as generator to brake and return power";
questions[117] = "118. What is plugging in motor control?"; answers[117] = "ans: Reversing supply to brake motor quickly";
questions[118] = "119. What is dynamic braking?"; answers[118] = "ans: Using DC injection to brake AC motor";
questions[119] = "120. What is mechanical braking?"; answers[119] = "ans: Using brakes to stop motor mechanically";

questions[120] = "121. What is conduit wiring?"; answers[120] = "ans: Wiring system using pipes for protection";
questions[121] = "122. What is trunking?"; answers[121] = "ans: Rectangular channels for cable routing";
questions[122] = "123. What is cable tray?"; answers[122] = "ans: Support system for multiple cables";
questions[123] = "124. What is gland plate?"; answers[123] = "ans: Plate for cable entry in control panel";
questions[124] = "125. What is cable gland?"; answers[124] = "ans: Device for securing and sealing cable entry";
questions[125] = "126. What is busbar chamber?"; answers[125] = "ans: Enclosure for busbar system";
questions[126] = "127. What is cable lug?"; answers[126] = "ans: Connector for cable to terminal";
questions[127] = "128. What is terminal block?"; answers[127] = "ans: For connecting multiple wires in panel";
questions[128] = "129. What is wire ferrule?"; answers[128] = "ans: sleeve for better wire connection in terminals";
questions[129] = "130. What is heat shrink tube?"; answers[129] = "ans: Tube that shrinks with heat for insulation";

questions[130] = "131. What is meggering?"; answers[130] = "ans: Testing insulation resistance with megger";
questions[131] = "132. What is continuity test?"; answers[131] = "ans: Checking complete path for current flow";
questions[132] = "133. What is earth resistance test?"; answers[132] = "ans: Measuring resistance of earth electrode";
questions[133] = "134. What is high pot test?"; answers[133] = "ans: High voltage test for insulation strength";
questions[134] = "135. What is commissioning?"; answers[134] = "ans: Process of making system operational after installation";
questions[135] = "136. What is FAT?"; answers[135] = "ans: Factory Acceptance Test";
questions[136] = "137. What is SAT?"; answers[136] = "ans: Site Acceptance Test";
questions[137] = "138. What is loop check?"; answers[137] = "ans: Verifying instrument loop from field to control room";
questions[138] = "139. What is calibration?"; answers[138] = "ans: Adjusting instrument to match standard";
questions[139] = "140. What is troubleshooting?"; answers[139] = "ans: Process of finding and fixing faults";

questions[140] = "141. What is conveyor system?"; answers[140] = "ans: For moving materials continuously";
questions[141] = "142. What is packaging machine?"; answers[141] = "ans: Automates product packaging";
questions[142] = "143. What is filling machine?"; answers[142] = "ans: Fills containers with liquids or powders";
questions[143] = "144. What is CNC machine?"; answers[143] = "ans: Computer Numerical Control machine";
questions[144] = "145. What is robotic arm?"; answers[144] = "ans: Programmable mechanical arm for automation";
questions[145] = "146. What is vision system?"; answers[145] = "ans: Camera-based inspection system";
questions[146] = "147. What is barcode reader?"; answers[146] = "ans: Reads barcode information";
questions[147] = "148. What is RFID?"; answers[147] = "ans: Radio Frequency Identification";
questions[148] = "149. What is weighing system?"; answers[148] = "ans: Measures weight of objects";
questions[149] = "150. What is temperature control system?"; answers[149] = "ans: Maintains desired temperature";

questions[150] = "151. How to calculate cable size?"; answers[150] = "ans: Based on current, voltage drop, and installation conditions";
questions[151] = "152. How to calculate motor current?"; answers[151] = "ans: I = P/(√3 × V × pf × efficiency) for 3-phase";
questions[152] = "153. How to calculate transformer rating?"; answers[152] = "ans: kVA = √3 × V × I / 1000";
questions[153] = "154. How to calculate battery backup?"; answers[153] = "ans: Backup time = (Battery Ah × Voltage)/(Load Watts)";
questions[154] = "155. How to calculate voltage drop?"; answers[154] = "ans: Vd = (2 × I × L × R)/1000 for single phase";
questions[155] = "156. How to calculate short circuit current?"; answers[155] = "ans: Based on transformer impedance and system voltage";
questions[156] = "157. How to calculate capacitor bank size?"; answers[156] = "ans: kVAR = kW × (tanφ1 - tanφ2)";
questions[157] = "158. How to calculate energy consumption?"; answers[157] = "ans: kWh = Power(kW) × Time(hours)";
questions[158] = "159. How to calculate motor horsepower?"; answers[158] = "ans: HP = (V × I × pf × efficiency)/746";
questions[159] = "160. How to calculate illumination?"; answers[159] = "ans: Lux = Lumens/Area in square meters";

questions[160] = "161. What is symbol for motor?"; answers[160] = "ans: Circle with M inside";
questions[161] = "162. What is symbol for transformer?"; answers[161] = "ans: Two coils with lines between";
questions[162] = "163. What is symbol for circuit breaker?"; answers[162] = "ans: Square with switch inside";
questions[163] = "164. What is symbol for relay?"; answers[163] = "ans: Rectangle with contacts";
questions[164] = "165. What is symbol for push button?"; answers[164] = "ans: Circle with line for NO/NC";
questions[165] = "166. What is symbol for limit switch?"; answers[165] = "ans: Square with lever";
questions[166] = "167. What is symbol for sensor?"; answers[166] = "ans: Diamond shape";
questions[167] = "168. What is symbol for fuse?"; answers[167] = "ans: Rectangle with line through middle";
questions[168] = "169. What is symbol for capacitor?"; answers[168] = "ans: Two parallel lines";
questions[169] = "170. What is symbol for resistor?"; answers[169] = "ans: Zigzag line";

questions[170] = "171. What is preventive maintenance?"; answers[170] = "ans: Scheduled maintenance to prevent failures";
questions[171] = "172. What is predictive maintenance?"; answers[171] = "ans: Maintenance based on equipment condition monitoring";
questions[172] = "173. What is corrective maintenance?"; answers[172] = "ans: Repair after failure occurs";
questions[173] = "174. What is breakdown maintenance?"; answers[173] = "ans: Emergency repair when equipment fails";
questions[174] = "175. What is condition monitoring?"; answers[174] = "ans: Monitoring equipment health parameters";
questions[175] = "176. What is vibration analysis?"; answers[175] = "ans: Monitoring vibration to detect machine faults";
questions[176] = "177. What is thermography?"; answers[176] = "ans: Using thermal imaging for inspection";
questions[177] = "178. What is oil analysis?"; answers[177] = "ans: Testing oil for contamination and wear particles";
questions[178] = "179. What is maintenance schedule?"; answers[178] = "ans: Planned timetable for maintenance activities";
questions[179] = "180. What is work order?"; answers[179] = "ans: Document authorizing maintenance work";

questions[180] = "181. What is quality control?"; answers[180] = "ans: Process of ensuring product quality";
questions[181] = "182. What is quality assurance?"; answers[181] = "ans: Systematic approach to quality management";
questions[182] = "183. What is inspection?"; answers[182] = "ans: Checking products against specifications";
questions[183] = "184. What is testing?"; answers[183] = "ans: Evaluating product performance";
questions[184] = "185. What is calibration certificate?"; answers[184] = "ans: Document proving instrument calibration";
questions[185] = "186. What is material certificate?"; answers[185] = "ans: Document proving material quality";
questions[186] = "187. What is test report?"; answers[186] = "ans: Document with test results";
questions[187] = "188. What is checklist?"; answers[187] = "ans: List of items to be checked";
questions[188] = "189. What is standard operating procedure?"; answers[188] = "ans: Documented procedure for routine tasks";
questions[189] = "190. What is non-conformance report?"; answers[189] = "ans: Document for recording quality issues";

questions[190] = "191. What is project planning?"; answers[190] = "ans: Defining project scope, schedule, and resources";
questions[191] = "192. What is Gantt chart?"; answers[191] = "ans: Bar chart showing project schedule";
questions[192] = "193. What is milestone?"; answers[192] = "ans: Significant event in project timeline";
questions[193] = "194. What is critical path?"; answers[193] = "ans: Longest path determining project duration";
questions[194] = "195. What is resource allocation?"; answers[194] = "ans: Assigning resources to project tasks";
questions[195] = "196. What is risk assessment?"; answers[195] = "ans: Identifying and evaluating project risks";
questions[196] = "197. What is progress report?"; answers[196] = "ans: Document showing project status";
questions[197] = "198. What is handover?"; answers[197] = "ans: Transferring completed project to client";
questions[198] = "199. What is as-built drawing?"; answers[198] = "ans: Drawing showing final installed configuration";
questions[199] = "200. What is project closure?"; answers[199] = "ans: Formal completion of project activities";
  totalQuestions =200;
}
