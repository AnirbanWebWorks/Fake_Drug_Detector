#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- 1. HARDWARE PINS ---
const int PIN_SOURCE = 25; // DAC Output (Sends voltage sweep)
const int PIN_SENSE  = 34; // ADC Input (Reads signal)

const int BUTTON_UP = 13;      
const int BUTTON_DOWN = 14;    
const int BUTTON_SELECT = 12;  
const int LED_GREEN = 18;     
const int LED_RED = 19;       

// --- 2. YOUR CALIBRATED RANGES ---
// Aspirin
const int ASPIRIN_MIN = 2670; 
const int ASPIRIN_MAX = 2800;

// Paracetamol
const int PARA_MIN    = 2520;
const int PARA_MAX    = 2669;

// Vitamin C
const int VITC_MIN    = 3200;
const int VITC_MAX    = 3400;

// Screen Setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Menu Data
const char *options[] = { "1. Aspirin", "2. Paracetamol", "3. Vitamin C" };
int selected = 0;
bool isTesting = false;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); 

  pinMode(BUTTON_UP, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(BUTTON_SELECT, INPUT_PULLUP);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(PIN_SENSE, INPUT); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.setRotation(2); 
  
  // Show Intro
  display.clearDisplay();
  display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 20); display.println("READY");
  display.display();
  delay(1000);
}

void loop() {
  if (!isTesting) {
    handleMenu();
  } else {
    runCVScan();
  }
}

void handleMenu() {
  // Navigation
  if (digitalRead(BUTTON_UP) == LOW) { selected--; if(selected < 0) selected = 2; delay(200); }
  if (digitalRead(BUTTON_DOWN) == LOW) { selected++; if(selected > 2) selected = 0; delay(200); }
  if (digitalRead(BUTTON_SELECT) == LOW) { isTesting = true; delay(300); }

  // Draw UI
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0); display.println("SELECT TARGET:");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  for(int i=0; i<3; i++) {
    int y = 20 + (i*15);
    if(i == selected) { display.setCursor(0, y); display.print(">"); }
    display.setCursor(15, y); display.println(options[i]);
  }
  display.display();
}

void runCVScan() {
  // 1. UI Feedback
  display.clearDisplay();
  display.setTextSize(2); 
  display.setCursor(10, 20); display.println("SWEEPING");
  display.setCursor(10, 40); display.println("VOLTAGE...");
  display.display();

  Serial.println("\n--- STARTING CYCLIC VOLTAMMETRY ---");
  
  int max_val = 0;
  
  // --- PHASE 1: FORWARD SCAN (0V -> 3.3V) ---
  for (int v = 0; v <= 255; v += 5) {
    dacWrite(PIN_SOURCE, v);   
    delay(5);                  
    int reading = analogRead(PIN_SENSE);
    if (reading > max_val) max_val = reading;
  }

  // --- PHASE 2: REVERSE SCAN (3.3V -> 0V) ---
  for (int v = 255; v >= 0; v -= 5) {
    dacWrite(PIN_SOURCE, v);
    delay(5);
    int reading = analogRead(PIN_SENSE);
    if (reading > max_val) max_val = reading;
  }
  
  // Turn off probe
  dacWrite(PIN_SOURCE, 0);

  Serial.print(">>> PEAK VALUE: "); Serial.println(max_val);

  // --- CHECK AGAINST SELECTED RANGE ---
  bool isAuthentic = false;

  // 0 = Aspirin, 1 = Paracetamol, 2 = Vitamin C
  if (selected == 0) {
      if (max_val >= ASPIRIN_MIN && max_val <= ASPIRIN_MAX) isAuthentic = true;
  }
  else if (selected == 1) {
      if (max_val >= PARA_MIN && max_val <= PARA_MAX) isAuthentic = true;
  }
  else if (selected == 2) {
      if (max_val >= VITC_MIN && max_val <= VITC_MAX) isAuthentic = true;
  }

  // --- DISPLAY RESULT ---
  display.clearDisplay();
  
  if (isAuthentic) {
    // PASS
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);
    
    display.setTextSize(2); display.setCursor(10, 10); display.println("PASSED");
    display.setTextSize(1); display.setCursor(10, 35); display.println("Authentic");
    // Show user what we found
    display.setCursor(10, 50); display.print("Val: "); display.println(max_val);
  } else {
    // FAIL
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, HIGH);
    
    display.setTextSize(2); display.setCursor(10, 10); display.println("FAKE!");
    display.setTextSize(1); display.setCursor(10, 35); display.println("Range Mismatch");
    display.setCursor(10, 50); display.print("Val: "); display.println(max_val);
  }
  display.display();

  // Wait for button to reset
  delay(1000);
  while(digitalRead(BUTTON_SELECT) == HIGH); 
  
  isTesting = false;
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  delay(500);
}