#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10
#define RST_PIN 9

MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600);
  SPI.begin();       // Inicializa bus SPI
  rfid.PCD_Init();    // Inicializa MFRC522
  
  Serial.println("--- Prueba de Lector RFID RC522 ---");
  Serial.println("Acerca un llavero o tarjeta...");
}

void loop() {
  // Comprueba si hay una tarjeta presente
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Intenta leer la información de la tarjeta
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Muestra el UID (identificador único) de la tarjeta en el monitor serie
  Serial.print("¡Tarjeta detectada! UID:");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  Serial.println();

  // Detiene la lectura actual para no repetir lecturas continuas
  rfid.PICC_HaltA();
}