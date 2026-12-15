# SmartPark – Parque de estacionamento inteligente

Projeto Integrador da unidade curricular **Projeto I** (LEEC, DEEC – Universidade de Coimbra, 2026/2027).

| | |
|---|---|
| **Autores** | Miguel Silva (2025213381) e Joaquim Nunes (2025217098) |
| **Versão** | 1.0 – versão final (duas placas ESP32) |
| **Data** | 15/12/2026 |

---

## O que é

Maquete de um parque de estacionamento ao ar livre com **4 lugares**, controlada por **duas placas ESP32** ligadas entre si.

- Um **sensor ultrassónico (HC-SR04)** em cada lugar mede a distância e diz se o lugar está **livre** ou **ocupado**.
- Um **LCD 16x2** à entrada mostra quantos lugares estão livres, ou `PARQUE CHEIO`.
- Uma **cancela** (servo) fecha quando o parque fica cheio e volta a abrir quando há um lugar livre.
- Uma **página web**, criada pela própria ESP32 por Wi-Fi, mostra no telemóvel o mapa do parque, os lugares livres e um gráfico dos últimos 5 minutos.
- Um **ecrã TFT** mostra o mapa do parque (lugar verde = livre, carro vermelho = ocupado).
- Um **LED RGB** em cada lugar fica **verde** quando está livre e **vermelho** quando está ocupado.
- Um **LDR** mede a luz e os **candeeiros** (LEDs brancos) acendem sozinhos quando escurece.

---

## Como funciona

| Placa | Modelo | O que faz |
|---|---|---|
| **ESP32 A** (entrada) | ESP32-C6-DevKitC-1 | Lê os 4 sensores, mostra os lugares livres no LCD, controla a cancela, cria a página web e envia o estado dos lugares para a placa B |
| **ESP32 B** (parque) | ESP32-DevKitC V4 | Recebe o estado dos lugares da placa A e mostra-o no TFT e nos LEDs RGB; trata sozinha da iluminação (LDR + candeeiros) |

As duas placas comunicam por **UART** (comunicação série): a A envia, de 500 em 500 ms, uma linha com 4 algarismos, um por lugar (`1` = ocupado, `0` = livre). Por exemplo, `1001` quer dizer que os lugares 1 e 4 estão ocupados.

---

## Estrutura do repositório

| Pasta / ficheiro | O que faz | Estado |
|---|---|---|
| `Placa_A_final/` | **Código final da ESP32 A**: sensores, LCD, cancela, página web e envio para a B | ✅ Versão final |
| `Placa_B_final/` | **Código final da ESP32 B**: mapa no TFT, LEDs RGB, LDR e candeeiros | ✅ Versão final |
| `Teste_sensores_ultrassonicos/` | Teste de **1 sensor** no Monitor Série | ✅ Testado |
| `Teste_dos_4_sensores_ultrassonicos_juntos/` | Os **4 sensores** juntos, medidos um de cada vez | ✅ Testado |
| `Sensores_ultrassonicos_plus_LCD_16x2_I2C/` | Os 4 sensores + **LCD 16x2 I2C** | Substituído pela `Placa_A_final` |
| `LDR_e_iluminacao_automatica/` | Primeiro teste do **LDR** + candeeiros | Substituído pela `Placa_B_final` |
| `code_lcd_sensores.ino` | Versão antiga com o LCD ligado em paralelo (6 fios de dados) | Substituída pela versão I2C |

---

## Material

- 2 placas ESP32 (ESP32-C6-DevKitC-1 e ESP32-DevKitC V4) + cabos USB
- 4 × sensor ultrassónico HC-SR04 (cada ECHO com um divisor de tensão, porque sai a 5 V e o ESP32 só aguenta 3,3 V)
- LCD 16x2 Keyestudio LCM1602 com módulo I2C
- Ecrã TFT 160x128 (controlador ST7735)
- Servo de rotação contínua (360°) para a cancela
- 4 × LED RGB (só usamos o vermelho e o verde)
- LEDs brancos (candeeiros)
- 1 × LDR + 1 × resistência de 10 kΩ
- Resistências para os LEDs (uma por cor / por LED) e para os divisores dos sensores
- Breadboards e fios

---

## Ligações

### ESP32 A – entrada (ESP32-C6-DevKitC-1)

| Componente | Pino(s) |
|---|---|
| Sensor lugar 1 | TRIG 18 · ECHO 19 |
| Sensor lugar 2 | TRIG 20 · ECHO 21 |
| Sensor lugar 3 | TRIG 22 · ECHO 23 |
| Sensor lugar 4 | TRIG 2 · ECHO 3 |
| LCD I2C | SDA 6 · SCL 7 |
| Servo da cancela (sinal) | GPIO 0 (alimentação no 5V) |
| Envio para a placa B (TX) | GPIO 5 |

### ESP32 B – parque (ESP32-DevKitC V4)

| Componente | Pino(s) |
|---|---|
| Receção da placa A (RX) | GPIO 16 |
| LED RGB lugar 1 (vermelho / verde) | 4 / 5 |
| LED RGB lugar 2 (vermelho / verde) | 18 / 19 |
| LED RGB lugar 3 (vermelho / verde) | 21 / 22 |
| LED RGB lugar 4 (vermelho / verde) | 23 / 32 |
| TFT | CS 27 · DC 26 · RST 25 · MOSI 13 · SCK 14 |
| LDR | GPIO 34 (divisor 3V3 → 10 kΩ → GPIO 34 → LDR → GND) |
| Candeeiros | GPIO 15 e GPIO 2 (cada LED com a sua resistência para o GND) |

### Ligação entre as placas

São só **2 fios**: **GPIO 5 da A → GPIO 16 da B** e **GND da A → GND da B**. Não se usam os pinos marcados RX/TX nas placas, porque esses são os da ligação ao PC por USB.

---

## Instalação

1. Instalar a **Arduino IDE**.
2. Adicionar as placas ESP32: *Ferramentas → Placa → Gestor de Placas* → procurar **esp32** (Espressif Systems) → Instalar.
3. Instalar as bibliotecas em *Sketch → Incluir Biblioteca → Gerir Bibliotecas*:
   - **LiquidCrystal I2C** (Frank de Brabander) – para o LCD (placa A)
   - **Adafruit ST7735 and ST7789 Library** – para o TFT (placa B). Quando perguntar, carregar em **Install All**, para instalar também a **Adafruit GFX Library** e a **Adafruit BusIO**.
4. Escolher a placa certa em *Ferramentas → Placa*:
   - ESP32 A → **ESP32C6 Dev Module** (ativar *USB CDC On Boot → Enabled* para ver o Monitor Série)
   - ESP32 B → **ESP32 Dev Module** (se o upload ficar em "Connecting...", carregar no botão **BOOT**)

---

## Como usar

1. Carregar `Placa_A_final` na ESP32 A e `Placa_B_final` na ESP32 B.
2. **Antes de ligar a placa A, pôr a cancela levantada (aberta).** O servo de 360° não sabe em que posição está, por isso o código assume que a cancela começa aberta.
3. Ligar as duas placas. Monitor Série: **9600** na placa A e **115200** na placa B.
4. No telemóvel, ligar à rede Wi-Fi **SmartPark** (palavra-passe `smartpark123`) e abrir **http://192.168.4.1**.
5. Pôr carrinhos nos lugares: o LCD, a página web, o TFT e os LEDs RGB atualizam-se. Com os 4 lugares ocupados, a cancela fecha.
6. Tapar o LDR: os candeeiros acendem.

Exemplo do Monitor Série da placa A:
```
L1: 2 cm OCUPADO | L2: 7 cm LIVRE | L3: 2 cm OCUPADO | L4: -1 cm LIVRE | Livres: 2/4
```
`-1` quer dizer que o sensor não recebeu eco (nada à frente), por isso o lugar conta como livre.

---

## Parâmetros que se podem ajustar

### Placa A

| Parâmetro | Valor | Para quê |
|---|---|---|
| `DIST_OCUPADO` | 5 cm | Abaixo desta distância o lugar conta como ocupado |
| `LEITURAS_PARA_MUDAR` | 3 | Um lugar só muda de estado depois de 3 medições seguidas iguais (evita que oscile) |
| `LCD_ENDERECO` | 0x27 | Endereço I2C do LCD; se o ecrã não mostrar nada, experimentar 0x3F |
| `LCD_INVERTIDO` | true | O LCD está montado de pernas para o ar (ver Notas) |
| `TEMPO_ECRA` | 3000 ms | Tempo de cada ecrã no LCD (alterna entre `SMARTPARK` e os lugares livres) |
| `PASSOS_FECHAR` / `PASSOS_ABRIR` | 10,5 / 12 | Nº de "passinhos" do servo para descer / subir a cancela |
| `PAUSA_PASSO` | 50 ms | Pausa entre passinhos: mais pequena = cancela mais rápida |
| `PARADO` | 1500 µs | Impulso em que o servo fica parado |

### Placa B

| Parâmetro | Valor | Para quê |
|---|---|---|
| `MODO_TESTE` | false | `true` = a placa B testa sozinha (os lugares mudam de 1,5 em 1,5 s), sem a placa A |
| `LIMIAR_ACENDE` | 2500 | Acima deste valor do LDR (0–4095) está escuro e os candeeiros acendem |
| `LIMIAR_APAGA` | 2000 | Abaixo deste valor volta a estar claro e os candeeiros apagam |
| `ANODO_COMUM` | false | `true` se os LEDs RGB forem de ânodo comum |

---

## Notas

- **Sensores:** são lidos **um de cada vez** (de 70 em 70 ms), para um sensor não apanhar o eco de outro. O HC-SR04 só mede bem a partir de ~2–3 cm, por isso o filtro de 3 medições seguidas evita que um lugar fique a saltar entre livre e ocupado.
- **Cancela:** o servo é de **rotação contínua**, por isso não vai para um ângulo, só roda ou para. A cancela mexe-se aos "passinhos" (roda 60 ms, para 50 ms), e o número de passos foi acertado na maquete. Para voltar a acertar, escrever no Monitor Série **`f`** (desce 1 passo) ou **`a`** (sobe 1 passo) e contar quantos são precisos.
- **LCD invertido:** o LCD ficou colado de pernas para o ar. O código escreve da direita para a esquerda, troca as linhas e desenha cada letra rodada 180° com `lcd.createChar`. O LCD só guarda 8 letras desenhadas de cada vez, por isso o ecrã alterna entre `SMARTPARK` e `LIVRES: X DE 4` (ou `PARQUE CHEIO`).
- **Iluminação:** usa **dois limiares** (histerese), para os candeeiros não ficarem a acender e apagar quando a luz está perto do limite. Funciona só na placa B e não depende da placa A.
- **LCD e TFT:** só são redesenhados quando alguma coisa muda, para não piscarem.
- O planeamento e o progresso do projeto estão no Trello do grupo.
