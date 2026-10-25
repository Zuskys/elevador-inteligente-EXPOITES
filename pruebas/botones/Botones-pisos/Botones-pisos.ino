const int botonPisoUno = 6;
const int botonPisoDos = 7;
const int botonPisoTres = 8;

void setup() {
  Serial.begin(9600);

  pinMode(botonPisoUno, INPUT_PULLUP);
  pinMode(botonPisoDos, INPUT_PULLUP);
  pinMode(botonPisoTres, INPUT_PULLUP);


  Serial.println("Sistema de botones iniciado.");
  Serial.println("Presiona el boton...");

}

void loop() {
 
 if (digitalRead(botonPisoUno) == LOW){
  Serial.println("Bajando...");
  delay(300);
 }
 if (digitalRead(botonPisoDos) == LOW){
  Serial.println("Subiendo Piso 2...");
  delay(300);
 }
 if (digitalRead(botonPisoTres) == LOW){
  Serial.println("Subiendo Piso 3...");
  delay(300);
 }
}
