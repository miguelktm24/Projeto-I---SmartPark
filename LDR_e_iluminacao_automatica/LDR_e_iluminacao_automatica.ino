// SmartPark - LDR e iluminação automática (candeeiros do parque)
// Placa: ESP32 B (Joaquim) - ESP32-DevKitC V4
// Na Arduino IDE: Tools -> Board -> "ESP32 Dev Module"
// Código: Miguel | Testes: Joaquim
//
// LDR (divisor de tensão, como no Lab3):
//   3V3 --- 10 kΩ ---+--- LDR --- GND
//                    |
//                 GPIO 34
// Mais escuro -> LDR com mais resistência -> valor lido MAIOR
//
// Candeeiros (LEDs brancos a 5V, ligados pelo TIP120):
//   GPIO 33 --- 1 kΩ --- base do TIP120
//   emissor do TIP120 --- GND
//   5V --- 100 Ω --- LED branco --- coletor do TIP120   (uma resistência por LED)

#define PINO_LDR   34   // pino ADC1: continua a ler com o Wi-Fi ligado
#define PINO_LUZES 33   // vai à base do TIP120

// Limiares (valores de 0 a 4095) - AJUSTAR com os valores do Serial Monitor
// Usamos dois limiares diferentes para as luzes não ficarem a piscar
#define LIMIAR_ACENDE 2500   // acima disto está escuro -> acende
#define LIMIAR_APAGA  2000   // abaixo disto está claro -> apaga

#define INTERVALO_LDR 500    // lê a luz de 500 em 500 ms

bool escuro = false;              // estado atual da iluminação (vai servir também para a página web)
unsigned long ultimaLeitura = 0;  // última vez que lemos o LDR

// Faz a média de 10 leituras para o valor não saltar tanto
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
  digitalWrite(PINO_LUZES, LOW);  // começa com os candeeiros apagados
  // o GPIO 34 só pode ser entrada, por isso não precisa de pinMode
}

void loop() {
  // só lê o LDR quando já passaram 500 ms (sem usar delay)
  if (millis() - ultimaLeitura >= INTERVALO_LDR) {
    ultimaLeitura = millis();

    int luz = lerLDR();

    // decide se está escuro ou claro
    if (escuro == false && luz > LIMIAR_ACENDE) {
      escuro = true;   // escureceu
    }
    else if (escuro == true && luz < LIMIAR_APAGA) {
      escuro = false;  // voltou a ficar claro
    }

    // acende ou apaga os candeeiros
    if (escuro) {
      digitalWrite(PINO_LUZES, HIGH);
    } else {
      digitalWrite(PINO_LUZES, LOW);
    }

    // mostra no Serial Monitor
    Serial.print("LDR: ");
    Serial.print(luz);
    if (escuro) {
      Serial.println("  -> ESCURO (candeeiros acesos)");
    } else {
      Serial.println("  -> CLARO (candeeiros apagados)");
    }
  }
}
