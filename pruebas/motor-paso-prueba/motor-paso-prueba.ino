#include <Stepper.h>

// PINES DE DRIVER
int in1 = 2;
int in2 = 3;
int in3 = 4;
int in4 = 5;

// 2048 pasos son una vuelta al motor
const int pasosPorVuelta = 2048;

Stepper motor(pasosPorVuelta, in1, in3, in2, in4);

// PINES DE BTNs
int btnHorario = 7;
int btnAntihorario = 6;

int tiempoEspera = 2000;

void setup()
{
  pinMode(btnHorario, INPUT_PULLUP);
  pinMode(btnAntihorario, INPUT_PULLUP);

  // velocidad del motor (tiene que ser entre 10-14)
  motor.setSpeed(12);
}

void loop()
{

  if (digitalRead(btnHorario) == LOW)
  {
    empezarMovimiento(pasosPorVuelta);
  }
  else if (digitalRead(btnAntihorario) == LOW)
  {
    empezarMovimiento(-pasosPorVuelta);
  }
}

void empezarMovimiento(int pasos)
{
  delay(tiempoEspera);
  motor.step(pasos);
  apagarMotor();
}

void apagarMotor()
{
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}
