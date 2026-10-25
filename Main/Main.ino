#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Stepper.h>

// ---------------- CONFIGURACIÓN AJUSTABLE ----------------
const byte VELOCIDAD_PWM = 250;     // 0-255, velocidad del motor DC
const bool SUBIR_INVERTIDO = false; // pone true si la cabina sube cuando debería bajar
const int DIR_ABRIR_PUERTA = 1;     // 1 o -1, invertir si la puerta se mueve al revés
const int PASOS_PUERTA = 2048;
const unsigned long ESPERA_PUERTA_MS = 5000;     // puerta abierta
const unsigned long TIMEOUT_BOTONERA_MS = 10000; // tiempo para elegir piso
const unsigned long TIMEOUT_VIAJE_MS = 20000;    // seguridad: corta el motor si no llega
// const bool MOSTRAR_UID_EN_DENEGADO = true; // muestra el UID en el LCD (útil para registrar tarjetas)

// ---------------- PINES ----------------
#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 28BYJ-48 + ULN2003: IN1=A2, IN2=A3, IN3=D0, IN4=D1.
// La librería Stepper necesita el orden IN1, IN3, IN2, IN4.
Stepper motorPuertas(PASOS_PUERTA, A2, 0, A3, 1);

const int BTN[3] = {6, 7, 8}; // Planta Baja, Piso 1, Piso 2
const int FC[3] = {2, 3, 4};  // Finales de carrera PB, P1, P2 (LOW = presionado)

const int IN1_MOTOR = A0;
const int IN2_MOTOR = A1;
const int ENA_MOTOR = 5;

const char *NOMBRE_PISO[3] = {"PB", "Piso 1", "Piso 2"};

// ---------------- TARJETAS REGISTRADAS ----------------
enum TipoTarjeta
{
    NORMAL,
    RESTRINGIDO
};

struct Tarjeta
{
    byte uid[4];
    TipoTarjeta tipo;
    byte pisoDestino; // solo se usa en RESTRINGIDO
    const char *nombre;
};

Tarjeta tarjetas[] = {
    {{0x13, 0x56, 0xAB, 0x78}, NORMAL, 0, "Maria"},
    {{0x44, 0x88, 0xCC, 0xDD}, RESTRINGIDO, 2, "Toto"},

};
const int CANT_TARJETAS = sizeof(tarjetas) / sizeof(tarjetas[0]);

int pisoActual = 0;

// ============================================================
// PANTALLA
// ============================================================
void mostrar(const char *l1, const char *l2 = "")
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(l1);
    lcd.setCursor(0, 1);
    lcd.print(l2);
}

void mostrarReposo()
{
    mostrar("ELEVA2", "Apoye su tarjeta");
}

// ============================================================
// MOTOR DC (CABINA)
// ============================================================
void detenerCabina()
{
    digitalWrite(IN1_MOTOR, LOW);
    digitalWrite(IN2_MOTOR, LOW);
}

void arrancarCabina(bool subir)
{
    bool sentido = SUBIR_INVERTIDO ? !subir : subir;
    digitalWrite(IN1_MOTOR, sentido ? HIGH : LOW);
    digitalWrite(IN2_MOTOR, sentido ? LOW : HIGH);
    analogWrite(ENA_MOTOR, VELOCIDAD_PWM);
}

bool fcPresionado(int piso)
{
    if (digitalRead(FC[piso]) == LOW)
    {
        delay(5);
        return digitalRead(FC[piso]) == LOW;
    }
    return false;
}

int pisoPorFinalDeCarrera()
{
    for (int i = 0; i < 3; i++)
    {
        if (fcPresionado(i))
            return i;
    }
    return -1;
}

bool moverA(int destino)
{
    if (destino == pisoActual)
        return true;

    bool subir = destino > pisoActual;
    char linea2[17];
    snprintf(linea2, sizeof(linea2), "%s %s", subir ? "Subiendo a" : "Bajando a", NOMBRE_PISO[destino]);
    mostrar("En movimiento", linea2);

    arrancarCabina(subir);
    unsigned long inicio = millis();

    // Solo se mira el final de carrera del destino
    while (!fcPresionado(destino))
    {
        if (millis() - inicio > TIMEOUT_VIAJE_MS)
        {
            detenerCabina();
            mostrar("ERROR: Motor", "Revise cabina");
            delay(3000);
            return false;
        }
    }

    detenerCabina();
    pisoActual = destino;
    return true;
}

// ============================================================
// PUERTA (PASO A PASO)
// ============================================================
void apagarBobinasPuerta()
{
    // Evita que el motor se caliente manteniendo corriente
    digitalWrite(A2, LOW);
    digitalWrite(A3, LOW);
    digitalWrite(0, LOW);
    digitalWrite(1, LOW);
}

void ciclosPuerta()
{
    mostrar("Abriendo puerta", NOMBRE_PISO[pisoActual]);
    motorPuertas.step(DIR_ABRIR_PUERTA * PASOS_PUERTA);
    apagarBobinasPuerta();

    mostrar("Puerta abierta", "Pase por favor");
    delay(ESPERA_PUERTA_MS);

    mostrar("Cerrando puerta", "Atencion");
    motorPuertas.step(-DIR_ABRIR_PUERTA * PASOS_PUERTA);
    apagarBobinasPuerta();
}

// ============================================================
// BOTONES
// ============================================================

int esperarBotonera()
{
    unsigned long inicio = millis();
    while (millis() - inicio < TIMEOUT_BOTONERA_MS)
    {
        for (int i = 0; i < 3; i++)
        {
            if (digitalRead(BTN[i]) == LOW)
            {
                delay(30);
                if (digitalRead(BTN[i]) == LOW)
                {
                    while (digitalRead(BTN[i]) == LOW)
                    { /* esperar a que suelte */
                    }
                    return i;
                }
            }
        }
    }
    return -1;
}

// ============================================================
// RFID
// ============================================================
int buscarTarjeta()
{
    if (rfid.uid.size != 4)
        return -1;
    for (int t = 0; t < CANT_TARJETAS; t++)
    {
        bool igual = true;
        for (byte i = 0; i < 4; i++)
        {
            if (rfid.uid.uidByte[i] != tarjetas[t].uid[i])
            {
                igual = false;
                break;
            }
        }
        if (igual)
            return t;
    }
    return -1;
}

/*void mostrarUID() {
  char buf[17];
  byte n = rfid.uid.size > 4 ? 4 : rfid.uid.size;
  int pos = snprintf(buf, sizeof(buf), "UID:");
  for (byte i = 0; i < n; i++) {
    pos += snprintf(buf + pos, sizeof(buf) - pos, "%02X%s", rfid.uid.uidByte[i], (i < n - 1) ? " " : "");
  }
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(buf);
}*/

// ============================================================
// SETUP
// ============================================================
void setup()
{
    SPI.begin();
    rfid.PCD_Init();

    lcd.init();
    lcd.backlight();

    for (int i = 0; i < 3; i++)
    {
        pinMode(BTN[i], INPUT_PULLUP);
        pinMode(FC[i], INPUT_PULLUP);
    }

    pinMode(IN1_MOTOR, OUTPUT);
    pinMode(IN2_MOTOR, OUTPUT);
    pinMode(ENA_MOTOR, OUTPUT);
    detenerCabina();

    motorPuertas.setSpeed(13);
    apagarBobinasPuerta();

    // ---- Calibración inicial: ubicar la cabina ----
    mostrar("ELEVA2", "Calibrando...");
    int p = pisoPorFinalDeCarrera();
    if (p >= 0)
    {
        pisoActual = p;
    }
    else
    {
        // si no hay ningún final de carrera activo baja hasta Planta Baja
        pisoActual = 2;
        if (!moverA(0))
        {
            mostrar("Falla calibracion", "Reinicie sistema");
            while (true)
            { /* detenido por seguridad */
            }
        }
    }

    mostrarReposo();
}

// ============================================================
// LOOP PRINCIPAL
// ============================================================
void loop()
{
    if (!rfid.PICC_IsNewCardPresent())
        return;
    if (!rfid.PICC_ReadCardSerial())
        return;

    int idx = buscarTarjeta();

    if (idx >= 0 && tarjetas[idx].tipo == NORMAL)
    {
        // ---------- INQUILINO NORMAL ----------
        mostrar("Bienvenido!", "Seleccione piso");
        int destino = esperarBotonera();

        if (destino >= 0)
        {
            if (moverA(destino))
            {
                ciclosPuerta();
            }
        }
        else
        {
            mostrar("Tiempo agotado", "Apoye tarjeta");
            delay(1500);
        }
    }
    else if (idx >= 0 && tarjetas[idx].tipo == RESTRINGIDO)
    {
        // ---------- INQUILINO RESTRINGIDO ----------
        char l1[17], l2[17];
        snprintf(l1, sizeof(l1), "Hola %s!", tarjetas[idx].nombre);
        snprintf(l2, sizeof(l2), "Subiendo a %s", NOMBRE_PISO[tarjetas[idx].pisoDestino]);
        mostrar(l1, l2);
        delay(1500);

        // los botones se ignoran
        if (moverA(tarjetas[idx].pisoDestino))
        {
            ciclosPuerta();
        }
    }
    else
    {
        // ---------- TARJETA NO REGISTRADA ----------
        mostrar("Acceso no", "autorizado");

        /*if (MOSTRAR_UID_EN_DENEGADO)
        {
            delay(1200);
            mostrar("Acceso denegado", "");
            mostrarUID();
        }*/
        delay(2500);
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    mostrarReposo();
}
