#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>
#include <EEPROM.h>
#include <SPI.h>
#include <SD.h>

#define NAME_LENGTH 20
#define STATUS_ADDR 800
#define SD_CS 10

SoftwareSerial mySerial(2, 3);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

File logFile;

int getFingerprintID();
uint8_t enrollFingerprint(uint8_t id);
void autoEnrollWithName();

void saveName(int id, String name);
String readName(int id);

void setStatus(int id, byte status);
byte getStatus(int id);

String getTime();

void deletePerson();
void clearName(int id);
void listPersons();
void searchByName();

void writeLog(int id, String name, String durum, String time);

/* ==================== SETUP ==================== */
void setup() {
  Serial.begin(9600);
  finger.begin(57600);

  Serial.println("PDKS Sistemi Hazir");

  Serial.println("Kayit: e");
  Serial.println("Sil: s");
  Serial.println("Liste: l");
  Serial.println("Isim Arama: a");

  if (!finger.verifyPassword()) {
    Serial.println("Sensor bulunamadi!");
    while (1);
  }

  /* SD KART BASLAT */
  if (!SD.begin(SD_CS)) {
    Serial.println("SD Kart baslatilamadi!");
  } else {
    Serial.println("SD Kart hazir.");
  }
}

/* ==================== LOOP ==================== */
void loop() {

  if (Serial.available()) {
    char komut = Serial.read();

    if (komut == 'e') autoEnrollWithName();
    if (komut == 's') deletePerson();
    if (komut == 'l') listPersons();
    if (komut == 'a') searchByName();
  }

  int id = getFingerprintID();

  if (id != -1) {

    String name = readName(id);
    byte status = getStatus(id);
    String time = getTime();

    if (status == 0) {
      Serial.print(name);
      Serial.print(" GIRIS yapti | Saat: ");
      Serial.println(time);

      writeLog(id, name, "GIRIS", time);   // ⭐ LOG

      setStatus(id, 1);
    }
    else {
      Serial.print(name);
      Serial.print(" CIKIS yapti | Saat: ");
      Serial.println(time);

      writeLog(id, name, "CIKIS", time);   // ⭐ LOG

      setStatus(id, 0);
    }

    delay(3000);
  }
}

/* ==================== SD LOG ==================== */
void writeLog(int id, String name, String durum, String time) {

  logFile = SD.open("log.txt", FILE_WRITE);

  if (logFile) {
    logFile.print(time);
    logFile.print(",");
    logFile.print(id);
    logFile.print(",");
    logFile.print(name);
    logFile.print(",");
    logFile.println(durum);

    logFile.close();
  } else {
    Serial.println("Log yazilamadi!");
  }
}

/* ==================== ISME GORE ARAMA ==================== */
void searchByName() {

  Serial.println("Aranacak isim gir:");

  while (!Serial.available());
  String search = Serial.readStringUntil('\n');
  search.trim();
  search.toLowerCase();

  bool bulundu = false;

  for (int id = 1; id <= 200; id++) {

    String name = readName(id);
    String lower = name;
    lower.toLowerCase();

    if (lower.indexOf(search) >= 0 && name.length() > 0) {

      Serial.print("ID: ");
      Serial.println(id);

      Serial.print("Isim: ");
      Serial.println(name);

      Serial.print("Durum: ");
      if (getStatus(id) == 1) Serial.println("ICERIDE");
      else Serial.println("DISARIDA");

      Serial.println("-----------------");

      bulundu = true;
    }
  }

  if (!bulundu) Serial.println("Kayit bulunamadi.");
}

/* ==================== PERSONEL LISTELE ==================== */
void listPersons() {

  Serial.println("----- PERSONEL LISTESI -----");

  int found = 0;

  for (int id = 1; id <= 200; id++) {

    String name = readName(id);

    if (name.length() > 0) {

      Serial.print("ID: ");
      Serial.print(id);

      Serial.print(" | Isim: ");
      Serial.print(name);

      Serial.print(" | Durum: ");

      if (getStatus(id) == 1) Serial.println("ICERIDE");
      else Serial.println("DISARIDA");

      found++;
    }
  }

  Serial.print("Toplam Kayit: ");
  Serial.println(found);
}

/* ==================== PERSONEL SIL ==================== */
void deletePerson() {

  Serial.println("Silinecek ID gir:");

  while (!Serial.available());
  int id = Serial.parseInt();

  finger.deleteModel(id);
  clearName(id);
  setStatus(id, 0);

  Serial.println("Silindi.");
}

void clearName(int id) {
  int addr = id * NAME_LENGTH;
  for (int i = 0; i < NAME_LENGTH; i++)
    EEPROM.write(addr + i, 0);
}

/* ==================== KAYIT ==================== */
void autoEnrollWithName() {

  finger.getTemplateCount();
  int newID = finger.templateCount + 1;

  Serial.print("Yeni ID: ");
  Serial.println(newID);

  Serial.println("Isim gir:");
  while (!Serial.available());

  String name = Serial.readStringUntil('\n');
  name.trim();

  saveName(newID, name);
  setStatus(newID, 0);

  enrollFingerprint(newID);
}

/* ==================== EEPROM ISIM ==================== */
void saveName(int id, String name) {
  int addr = id * NAME_LENGTH;
  for (int i = 0; i < NAME_LENGTH; i++) {
    if (i < name.length()) EEPROM.write(addr + i, name[i]);
    else EEPROM.write(addr + i, 0);
  }
}

String readName(int id) {
  char name[NAME_LENGTH];
  int addr = id * NAME_LENGTH;
  for (int i = 0; i < NAME_LENGTH; i++)
    name[i] = EEPROM.read(addr + i);
  return String(name);
}

/* ==================== DURUM ==================== */
void setStatus(int id, byte status) {
  EEPROM.write(STATUS_ADDR + id, status);
}

byte getStatus(int id) {
  return EEPROM.read(STATUS_ADDR + id);
}

/* ==================== SAAT ==================== */
String getTime() {
  unsigned long seconds = millis() / 1000;
  int hour = (seconds / 3600) % 24;
  int minute = (seconds / 60) % 60;
  int sec = seconds % 60;

  char buffer[10];
  sprintf(buffer, "%02d:%02d:%02d", hour, minute, sec);
  return String(buffer);
}

/* ==================== PARMAK OKUMA ==================== */
int getFingerprintID() {
  if (finger.getImage() != FINGERPRINT_OK) return -1;
  if (finger.image2Tz() != FINGERPRINT_OK) return -1;
  if (finger.fingerSearch() != FINGERPRINT_OK) return -1;
  return finger.fingerID;
}

/* ==================== PARMAK KAYDET ==================== */
uint8_t enrollFingerprint(uint8_t id) {
  int p = -1;
  Serial.println("Parmagini koy...");

  while (p != FINGERPRINT_OK) p = finger.getImage();
  finger.image2Tz(1);

  Serial.println("Cek...");
  delay(2000);

  Serial.println("Tekrar koy...");
  p = 0;
  while (p != FINGERPRINT_OK) p = finger.getImage();
  finger.image2Tz(2);

  finger.createModel();
  finger.storeModel(id);

  Serial.println("Kayit tamam!");
  return p;
}
