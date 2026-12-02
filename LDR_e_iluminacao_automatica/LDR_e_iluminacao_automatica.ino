// SmartPark - LDR e iluminação automática (candeeiros do parque)
// Placa: ESP32-DevKitC V4
// Mais escuro -> LDR com mais resistência -> valor lido MAIOR
#define PINO_LDR   34
#define PINO_LUZES 33

#define LIMIAR_ACENDE 2500   // acima disto está escuro
#define LIMIAR_APAGA  2000   // abaixo disto está claro

bool escuro = false;
unsigned long ultimaLeitura = 0;

// média de 10 leituras
int lerLDR() {
  long soma = 0;
  for (int i = 0; i < 10; i++) {
    soma = soma + analogRead(PINO_LDR);
  }
  return soma / 10;
}

void setup() {
  Serial.begin(9600);
  pinMode(PINO_LUZES, OUTPUT);
  digitalWrite(PINO_LUZES, LOW);
}

void loop() {
  // lê o LDR de 500 em 500 ms
  if (millis() - ultimaLeitura >= 500) {
    ultimaLeitura = millis();

    int luz = lerLDR();

    if (escuro == false && luz > LIMIAR_ACENDE) {
      escuro = true;
    }
    else if (escuro == true && luz < LIMIAR_APAGA) {
      escuro = false;
    }

    digitalWrite(PINO_LUZES, escuro ? HIGH : LOW);

    Serial.print("LDR: ");
    Serial.print(luz);
    Serial.println(escuro ? " -> ESCURO" : " -> CLARO");
  }
}