#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

int senzori[6] = {A0, A1, A2, A3, A4, A5};
int locuri_libere = 6;
int stareVeche[6] = {0, 0, 0, 0, 0, 0};
int prag = 200;

int pinVerde = 4;
int pinGalben = 5;
int pinRosu = 6;

int durataTichet = 30; 
int indexDurata = 0;
const int durataOptions[3] = {30, 60, 120};
const char* numeDurata[3] = {"30 minute", "1 ora", "2 ore"};

unsigned long lastSelectTime = 0;
const unsigned long selectDelay = 500;

bool lastButonState = HIGH;
unsigned long lastDebounceTime = 0;

#define PIN_LUMINA 8
#define NUM_LEDS 61
Adafruit_NeoPixel inel = Adafruit_NeoPixel(NUM_LEDS, PIN_LUMINA, NEO_GRB + NEO_KHZ800);

Servo poarta;
int pinServo = 3;
int pinButon = 2;
volatile bool butonApasat = false;

int pinSelect = 7;

#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);

unsigned long previousMillis = 0;
const long interval = 100;
int animatieCounter = 0;

const unsigned long DEBOUNCE_DELAY = 200;
volatile unsigned long lastButonInterrupt = 0;

void setup() {
  Serial.begin(9600);

  pinMode(pinVerde, OUTPUT);
  pinMode(pinGalben, OUTPUT);
  pinMode(pinRosu, OUTPUT);

  poarta.attach(pinServo);
  poarta.write(90);
  poarta.detach();

  pinMode(pinButon, INPUT_PULLUP);
  pinMode(pinSelect, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pinButon), butonISR, FALLING);

  SPI.begin();
  rfid.PCD_Init();
  delay(50);
  Serial.println("RFID Ready");

  digitalWrite(pinVerde, HIGH);
  digitalWrite(pinRosu, LOW);
  digitalWrite(pinGalben, LOW);

  inel.begin();
  inel.setBrightness(100);
  inel.show();
  delay(1000);

  Serial.println("=== SISTEM PARCARE PORNIT ===");
  Serial.println("Apasa butonul pe pinul 7 pentru a schimba durata");
  Serial.print("Durata curenta: ");
  Serial.println(numeDurata[indexDurata]);
  Serial.println("=============================");
}

void butonISR() {
  unsigned long currentTime = millis();
  if (currentTime - lastButonInterrupt > DEBOUNCE_DELAY) {
    butonApasat = true;
    lastButonInterrupt = currentTime;
    Serial.println("Buton manual APASAT");
  }
}

bool citesteButonPoarta() {
  bool citit = digitalRead(pinButon);
  if(citit != lastButonState) {
    lastDebounceTime = millis();
  }
  if((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    if(citit == LOW) {
      lastButonState = citit;
      return true;
    }
  }
  lastButonState = citit;
  return false;
}

void verificaButonSelectie() {
  if(digitalRead(pinSelect) == LOW) {
    if(millis() - lastSelectTime > selectDelay) {
      indexDurata = (indexDurata + 1) % 3;
      durataTichet = durataOptions[indexDurata];
      
      Serial.print("📅 Durata selectata: ");
      Serial.println(numeDurata[indexDurata]);
      
      lastSelectTime = millis();
    }
    delay(300);
  }
}

void updateSemafor() {
  if(locuri_libere == 0) {
    digitalWrite(pinRosu, HIGH);
    digitalWrite(pinVerde, LOW);
    digitalWrite(pinGalben, LOW);
  } else {
    digitalWrite(pinRosu, LOW);
    digitalWrite(pinVerde, HIGH);
    digitalWrite(pinGalben, LOW);
  }
}

void animatieJumatate() {
  unsigned long currentMillis = millis();
  
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    
    inel.clear();
    
    for(int i = 0; i < NUM_LEDS; i++) {
      int brightness = (i + animatieCounter) % NUM_LEDS;
      if(brightness < NUM_LEDS/2) {
        inel.setPixelColor((i + animatieCounter) % NUM_LEDS, inel.Color(50, 50, 150));
      }
    }
    
    animatieCounter = (animatieCounter + 1) % NUM_LEDS;
    inel.show();
  }
}

void animatieIluminare() {
  static unsigned long previousMillisAnim = 0;
  static int animatieCounterAnim = 0;
  static int patternCounter = 0;
  const long intervalAnim = 50;
  
  unsigned long currentMillis = millis();
  
  if (currentMillis - previousMillisAnim >= intervalAnim) {
    previousMillisAnim = currentMillis;
    
    inel.clear();
    
    int pattern = patternCounter / 100;
    
    switch(pattern % 4) {
      case 0:
        for(int i = 0; i < NUM_LEDS; i++) {
          float wave1 = (sin((i * 0.3 + animatieCounterAnim * 0.1) * 2 * PI / NUM_LEDS) + 1) * 0.5;
          float wave2 = (cos((i * 0.5 + animatieCounterAnim * 0.05) * 2 * PI / NUM_LEDS) + 1) * 0.5;
          int white = 100 + int(155 * wave1);
          int blue = int(100 * wave2);
          inel.setPixelColor(i, inel.Color(white, white, white + blue));
        }
        break;
        
      case 1:
        int baseBrightness = 80 + int(60 * sin(animatieCounterAnim * 0.2));
        for(int i = 0; i < NUM_LEDS; i++) {
          int white = baseBrightness;
          if(random(100) < 10) {
            white = 200 + random(55);
          }
          int warm = random(20);
          inel.setPixelColor(i, inel.Color(white + warm, white, white - warm));
        }
        break;
        
      case 2:
        for(int i = 0; i < NUM_LEDS; i++) {
          float pos = float(i + animatieCounterAnim) / NUM_LEDS;
          int r, g, b;
          if(pos < 0.33) {
            r = 255; g = 200 + random(30); b = 150;
          } else if(pos < 0.66) {
            r = 255; g = 220 + random(20); b = 180;
          } else {
            r = 255; g = 240 + random(15); b = 200;
          }
          r = r * 0.4; g = g * 0.4; b = b * 0.4;
          inel.setPixelColor(i, inel.Color(r, g, b));
        }
        break;
        
      case 3:
        for(int i = 0; i < NUM_LEDS; i++) {
          int baseWhite = 120;
          float aurora1 = (sin((i * 0.2 + animatieCounterAnim * 0.08)) + 1) * 0.5;
          float aurora2 = (cos((i * 0.15 + animatieCounterAnim * 0.12)) + 1) * 0.5;
          int r = baseWhite + int(30 * aurora1);
          int g = baseWhite + int(40 * aurora2);
          int b = baseWhite + int(50 * (aurora1 * aurora2));
          inel.setPixelColor(i, inel.Color(r, g, b));
        }
        break;
    }
    
    animatieCounterAnim++;
    patternCounter++;
    if(patternCounter > 1000) patternCounter = 0;
    inel.show();
  }
}

void updateLumina() {
  if(locuri_libere == 6) {
    inel.clear();
    inel.show();
  } 
  else if(locuri_libere >= 4) {
    inel.clear();
    for(int i = 0; i < NUM_LEDS; i++) {
      inel.setPixelColor(i, inel.Color(0, 0, 255));
    }
    inel.show();
  } 
  else if(locuri_libere == 3) {
    animatieIluminare();
  } 
  else if(locuri_libere == 2 || locuri_libere == 1) {
    inel.clear();
    for(int i = 0; i < NUM_LEDS; i++) {
      inel.setPixelColor(i, inel.Color(0, 0, 150)); 
    }
    inel.show();
  }
  else if(locuri_libere == 0) {
    inel.clear();
    for(int i = 0; i < NUM_LEDS; i++) {
      inel.setPixelColor(i, inel.Color(255, 255, 255));
    }
    inel.show();
  }
}

void citireSenzori() {
  locuri_libere = 0;

  for(int i = 0; i < 6; i++){
    int valoare = analogRead(senzori[i]);
    bool ocupat = (valoare < prag);

    if(!ocupat) locuri_libere++;

    if(ocupat != stareVeche[i]) {
      stareVeche[i] = ocupat;
      Serial.print("Loc ");
      Serial.print(i+1);
      Serial.println(ocupat ? " -> OCUPAT" : " -> LIBER");
    }
  }
}


bool citireRFID() {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  if (!rfid.PICC_ReadCardSerial()) return false;

  Serial.print("Tichet validat! UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? "0" : "");
    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  rfid.PICC_HaltA();
  return true;
}

void loop() {
  citireSenzori();
  updateSemafor();
  updateLumina();

  verificaButonSelectie();

  if(citireRFID()) {
    Serial.print("Tichet emis pentru ");
    Serial.print(numeDurata[indexDurata]);
    Serial.println("!");
  
  }

  if(citesteButonPoarta()) {
    if(locuri_libere == 0) {
      Serial.println("ATENTIE: Parcarea este plina! Nu se poate deschide poarta!");
    } else {
      poarta.attach(pinServo);
      Serial.println("Deschid poarta manual...");
      poarta.write(180);
      delay(1000);
      poarta.write(90);
      delay(500);
      Serial.println("Poarta inchisa");
      poarta.detach();
    }
  }

  delay(200);
}