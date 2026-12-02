# SmartPark – Parque de estacionamento inteligente

Projeto Integrador da unidade curricular **Projeto I** (LEEC, DEEC – Universidade de Coimbra, 2026/2027).

| | |
|---|---|
| **Autores** | Miguel Silva (2025213381) e Joaquim Nunes |
| **Versão** | 0.3 – sensores ultrassónicos + LCD |
| **Data** | 02/12/2026 |

---

## O que é

Maquete de um parque de estacionamento ao ar livre com **4 lugares**, controlada por **ESP32**.

- Um **sensor ultrassónico (HC-SR04)** em cada lugar mede a distância e diz se o lugar está **livre** ou **ocupado**.
- Um **LCD 16x2** à entrada mostra quantos lugares estão livres (`Livres: 2/4`) ou `PARQUE CHEIO`.
- Em desenvolvimento: LDR e iluminação automática, LED RGB em cada lugar, mapa do parque no ecrã TFT e página web no telemóvel (Wi-Fi).

---

## Estrutura do repositório

| Pasta / ficheiro | O que faz | Estado |
|---|---|---|
| `Teste_sensores_ultrassonicos/` | Teste de **1 sensor**: mostra a distância e se o lugar está livre ou ocupado no Monitor Série | ✅ Testado |
| `Teste_dos_4_sensores_ultrassonicos_juntos/` | Os **4 sensores** juntos, medidos um de cada vez, com o resumo dos lugares livres no Monitor Série | ✅ Testado |
| `Sensores_ultrassonicos_plus_LCD_16x2_I2C/` | Os 4 sensores + **LCD 16x2 I2C** com os lugares livres | ✅ Versão atual |
| `code_lcd_sensores.ino` | Versão anterior com o LCD ligado em paralelo (6 fios de dados) | Substituída pela versão I2C |

---

## Material necessário

- ESP32 (testado no ESP32-C6 DevKit; o grupo usa 2 placas ESP32)
- 4 × sensor ultrassónico HC-SR04
- LCD 16x2 Keyestudio LCM1602 com módulo I2C (só 4 fios: GND, VCC, SDA, SCL)
- Breadboard e fios

---

## Ligações (pinos do ESP32)

| Componente | Pino(s) |
|---|---|
| Sensor lugar 1 | TRIG 18 · ECHO 19 |
| Sensor lugar 2 | TRIG 20 · ECHO 21 |
| Sensor lugar 3 | TRIG 22 · ECHO 23 |
| Sensor lugar 4 | TRIG 2 · ECHO 3 |
| LCD I2C | SDA 6 · SCL 7 |

Cada sensor tem o seu pino TRIG e o seu pino ECHO.

---

## Instalação

1. Instalar a **Arduino IDE**.
2. Adicionar as placas ESP32: *Ferramentas → Placa → Gestor de Placas* → procurar **esp32** (Espressif Systems) → Instalar.
3. Instalar a biblioteca do LCD: *Sketch → Incluir Biblioteca → Gerir Bibliotecas* → procurar **LiquidCrystal I2C** (Frank de Brabander) → Instalar.
4. Escolher a placa certa em *Ferramentas → Placa* (por exemplo, **ESP32C6 Dev Module**) e a porta COM.

---

## Como usar

1. Abrir a pasta do programa que se quer testar (por exemplo, `Sensores_ultrassonicos_plus_LCD_16x2_I2C`).
2. Carregar o código para o ESP32 (botão **Upload**).
3. Abrir o **Monitor Série** a **9600 baud** para ver as distâncias e o estado de cada lugar.
4. No LCD aparece `SmartPark` e, por baixo, o número de lugares livres.

Exemplo do Monitor Série:
```
L1: 12 cm LIVRE | L2: 3 cm OCUPADO | L3: -1 cm LIVRE | L4: 15 cm LIVRE | Livres: 3/4
```
`-1` quer dizer que o sensor não recebeu eco (nada à frente), por isso o lugar conta como livre.

---

## Parâmetros que se podem ajustar

| Parâmetro | Valor | Para quê |
|---|---|---|
| `NUM_LUGARES` | 4 | Número de lugares do parque |
| `DIST_OCUPADO` | 5 cm | Abaixo desta distância o lugar conta como ocupado (ajustar na maquete) |
| `LCD_ENDERECO` | 0x27 | Endereço I2C do LCD; se o ecrã não mostrar nada, experimentar 0x3F |
| Intervalo entre medições | 70 ms | Os sensores são medidos um de cada vez, para os ecos não se misturarem |

---

## Notas

- Os sensores são lidos **um de cada vez**: se dispararem todos ao mesmo tempo, um sensor pode apanhar o eco de outro.
- O LCD só é atualizado quando o número de lugares livres muda, para não piscar.
- O planeamento e o progresso do projeto estão no Trello do grupo.
