// tarjeta: A5 AB C9 06
// llavero: 4A FC 69 06
// telefono mama: 01 02 03 04


#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10
#define RST_PIN 9

MFRC522 mfrc522(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600); // Iniciamos el Monitor Serie
  SPI.begin();        // Iniciamos el bus SPI
  mfrc522.PCD_Init(); // Iniciamos el lector RFID
  
  Serial.println("Lector iniciado. Acerca la tarjeta...");
}

void loop() {
  // Busca nuevas tarjetas
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  // Lee la tarjeta
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Muestra el UID (código) en el Monitor Serie
  Serial.print("UID de la tarjeta:");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
  }
  Serial.println();
  
  // Pausa para no leer la misma tarjeta 100 veces por segundo
  delay(1000); 
}