// SmartPark - Placa B (ESP32-DevKitC V4)
// Projeto I
// Mapa do parque no TFT + LED RGB em cada lugar + LDR e candeeiros
// O estado dos lugares vem da placa A pela UART
// Biblioteca: "Adafruit ST7735 and ST7789" (instala também a Adafruit GFX) - Library Manager

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ---- Pins do TFT ----
#define TFT_CS    27
#define TFT_DC    26
#define TFT_RST   25
#define TFT_MOSI  13
#define TFT_SCK   14

#define NUM_LUGARES 4

// true  = teste sem a placa A (os lugares mudam sozinhos de 1,5 em 1,5 s)
// false = usa o estado que chega da placa A
#define MODO_TESTE false

// UART vinda da placa A
#define UART_RX 16   // liga ao GPIO 5 da placa A
#define UART_TX 17   // não está ligado a nada, mas a Serial2 precisa de um pino TX

// LEDs RGB: só vermelho e verde (a perna do azul fica desligada)
// vermelho com 220 ohm, verde com 100 ohm
const int LED_R[NUM_LUGARES] = {4, 18, 21, 23};
const int LED_G[NUM_LUGARES] = {5, 19, 22, 32};

// se os LEDs forem de ânodo comum (perna comprida ao 3V3), mudar para true
#define ANODO_COMUM false

// LDR (igual ao código LDR_e_iluminacao_automatica do GitHub)
// 3V3 -> 10k -> GPIO 34 -> LDR -> GND
// Mais escuro -> LDR com mais resistência -> valor lido MAIOR
#define PINO_LDR 34

#define LIMIAR_ACENDE 2500   // acima disto está escuro
#define LIMIAR_APAGA  2000   // abaixo disto está claro

// candeeiros sem transístor: 6 LEDs brancos, 2 em cada pino
// cada LED com a sua resistência (100 ohm) para o GND
#define NUM_PINOS_LUZES 3
const int PINOS_LUZES[NUM_PINOS_LUZES] = {33, 15, 2};

bool escuro = false;
unsigned long ultimaLeituraLDR = 0;

// estado dos lugares que chegou da placa A
bool estadoRecebido[NUM_LUGARES] = {false, false, false, false};

// SPI por software: (CS, DC, MOSI, SCK, RST)
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);

// Layout (ecrã 160x128, modo horizontal)
const int LUG_W = 32;
const int LUG_H = 52;
const int LUG_GAP = 6;
const int LUG_Y = 24;
const int LUG_X0 = (160 - (NUM_LUGARES * LUG_W + (NUM_LUGARES - 1) * LUG_GAP)) / 2;

#define COR_FUNDO   ST77XX_BLACK
#define COR_ASFALTO 0x2104   // cinzento escuro
#define COR_LIVRE   ST77XX_GREEN
#define COR_OCUP    ST77XX_RED

bool estadoAnterior[NUM_LUGARES];
int livresAnterior = -1;

int lugarX(int i) { return LUG_X0 + i * (LUG_W + LUG_GAP); }

// Desenha um carrinho visto de cima
void desenharCarro(int x, int y) {
  tft.fillRoundRect(x + 6, y + 6, LUG_W - 12, LUG_H - 12, 4, ST77XX_WHITE);
  tft.fillRect(x + 9, y + 12, LUG_W - 18, 8, ST77XX_BLUE);                 // para-brisas
  tft.fillRect(x + 9, y + LUG_H - 20, LUG_W - 18, 6, ST77XX_BLUE);         // vidro traseiro
  tft.fillRect(x + 3, y + 10, 3, 8, ST77XX_YELLOW);                        // rodas
  tft.fillRect(x + LUG_W - 6, y + 10, 3, 8, ST77XX_YELLOW);
  tft.fillRect(x + 3, y + LUG_H - 18, 3, 8, ST77XX_YELLOW);
  tft.fillRect(x + LUG_W - 6, y + LUG_H - 18, 3, 8, ST77XX_YELLOW);
}

void desenharLugar(int i, bool ocupado) {
  int x = lugarX(i);
  int cor = ocupado ? COR_OCUP : COR_LIVRE;

  // fundo + moldura do lugar
  tft.fillRect(x, LUG_Y, LUG_W, LUG_H, COR_ASFALTO);
  tft.drawRect(x, LUG_Y, LUG_W, LUG_H, cor);
  tft.drawRect(x + 1, LUG_Y + 1, LUG_W - 2, LUG_H - 2, cor);

  if (ocupado) {
    desenharCarro(x, LUG_Y);
  } else {
    tft.setTextColor(COR_LIVRE);
    tft.setTextSize(3);
    tft.setCursor(x + 9, LUG_Y + 14);
    tft.print("P");
  }

  // número do lugar por baixo
  tft.fillRect(x, LUG_Y + LUG_H + 2, LUG_W, 10, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(x + LUG_W / 2 - 3, LUG_Y + LUG_H + 3);
  tft.print(i + 1);
}

void desenharCabecalho(int livres) {
  tft.fillRect(0, 0, 160, 20, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(0x5D7F);              // azul claro
  tft.setCursor(4, 6);
  tft.print("Smart");
  tft.setTextColor(ST77XX_WHITE);
  tft.print("Park");

  tft.setTextColor(livres == 0 ? COR_OCUP : COR_LIVRE);
  tft.setCursor(86, 6);
  if (livres == 0) tft.print("CHEIO     ");
  else { tft.print("Livres: "); tft.print(livres); tft.print("/"); tft.print(NUM_LUGARES); }
}

void desenharEstrada() {
  tft.fillRect(0, 98, 160, 30, COR_ASFALTO);
  for (int x = 4; x < 160; x += 20) tft.fillRect(x, 112, 10, 2, ST77XX_YELLOW);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(4, 101);
  tft.print("ENTRADA >");
}

void desenharMapaCompleto(bool ocupado[]) {
  tft.fillScreen(COR_FUNDO);
  desenharEstrada();
  int livres = 0;
  for (int i = 0; i < NUM_LUGARES; i++) {
    desenharLugar(i, ocupado[i]);
    estadoAnterior[i] = ocupado[i];
    if (!ocupado[i]) livres++;
  }
  desenharCabecalho(livres);
  livresAnterior = livres;
}

// Chama isto sempre que lês os sensores: só redesenha o que mudou
void atualizarMapa(bool ocupado[]) {
  int livres = 0;
  for (int i = 0; i < NUM_LUGARES; i++) {
    if (ocupado[i] != estadoAnterior[i]) {
      desenharLugar(i, ocupado[i]);
      estadoAnterior[i] = ocupado[i];
    }
    if (!ocupado[i]) livres++;
  }
  if (livres != livresAnterior) {
    desenharCabecalho(livres);
    livresAnterior = livres;
  }
}

// ================== LEDs RGB ==================

// acende ou apaga uma cor do LED, conforme o tipo de LED
void escreverLed(int pino, bool aceso) {
  if (ANODO_COMUM) {
    digitalWrite(pino, aceso ? LOW : HIGH);
  } else {
    digitalWrite(pino, aceso ? HIGH : LOW);
  }
}

// vermelho = ocupado, verde = livre
void atualizarLedsRGB(bool ocupado[]) {
  for (int i = 0; i < NUM_LUGARES; i++) {
    escreverLed(LED_R[i], ocupado[i]);
    escreverLed(LED_G[i], !ocupado[i]);
  }
}

// ================== LDR e candeeiros ==================

// média de 10 leituras
int lerLDR() {
  long soma = 0;
  for (int i = 0; i < 10; i++) {
    soma = soma + analogRead(PINO_LDR);
  }
  return soma / 10;
}

// liga ou desliga os 3 pinos dos candeeiros ao mesmo tempo
void ligarCandeeiros(bool ligar) {
  for (int i = 0; i < NUM_PINOS_LUZES; i++) {
    digitalWrite(PINOS_LUZES[i], ligar ? HIGH : LOW);
  }
}

void atualizarIluminacao() {
  int luz = lerLDR();

  if (escuro == false && luz > LIMIAR_ACENDE) {
    escuro = true;
  }
  else if (escuro == true && luz < LIMIAR_APAGA) {
    escuro = false;
  }

  ligarCandeeiros(escuro);

  Serial.print("LDR: ");
  Serial.print(luz);
  Serial.println(escuro ? " -> ESCURO" : " -> CLARO");
}

// ================== UART (placa A) ==================

// A placa A envia uma linha com 4 algarismos, um por lugar: '1' = ocupado, '0' = livre
// Exemplo: "1001" -> lugares 1 e 4 ocupados
// Devolve true se chegou uma mensagem válida
bool receberDaPlacaA() {
  if (Serial2.available() == 0) return false;

  String msg = Serial2.readStringUntil('\n');
  msg.trim();   // tira o '\r' do fim

  if (msg.length() != NUM_LUGARES) return false;   // mensagem estragada: ignora

  for (int i = 0; i < NUM_LUGARES; i++) {
    estadoRecebido[i] = (msg[i] == '1');
  }
  return true;
}

// ================== SETUP / LOOP ==================

void setup() {
  Serial.begin(115200);
  tft.initR(INITR_BLACKTAB);   // usa a mesma variante que funcionou no teste
  tft.setRotation(1);          // horizontal: 160x128
  tft.setTextWrap(false);

  bool inicial[NUM_LUGARES] = {false, false, false, false};
  desenharMapaCompleto(inicial);

  // UART da placa A
  Serial2.begin(9600, SERIAL_8N1, UART_RX, UART_TX);

  // LEDs RGB e candeeiros como saídas
  for (int i = 0; i < NUM_LUGARES; i++) {
    pinMode(LED_R[i], OUTPUT);
    pinMode(LED_G[i], OUTPUT);
  }
  for (int i = 0; i < NUM_PINOS_LUZES; i++) {
    pinMode(PINOS_LUZES[i], OUTPUT);
  }
  ligarCandeeiros(false);
  atualizarLedsRGB(inicial);   // começa tudo verde (livre)
}

void loop() {
  if (MODO_TESTE) {
    // TESTE: alterna um lugar a cada 1,5 s
    static bool ocupado[NUM_LUGARES] = {false, false, false, false};
    static int n = 0;
    ocupado[n % NUM_LUGARES] = !ocupado[n % NUM_LUGARES];
    n++;
    atualizarMapa(ocupado);
    atualizarLedsRGB(ocupado);
    delay(1500);
  } else {
    // a sério: só atualiza quando chega uma mensagem da placa A
    if (receberDaPlacaA()) {
      atualizarMapa(estadoRecebido);
      atualizarLedsRGB(estadoRecebido);
    }
  }

  // lê o LDR de 500 em 500 ms
  // (no modo de teste, por causa do delay(1500), só lê de 1,5 em 1,5 s)
  if (millis() - ultimaLeituraLDR >= 500) {
    ultimaLeituraLDR = millis();
    atualizarIluminacao();
  }
}
