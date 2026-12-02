# LDR e iluminação automática

**Placa:** ESP32 B (ESP32-DevKitC V4) · **Código:** Miguel · **Testes:** Joaquim

Lê a luz com o LDR e acende os candeeiros (LEDs brancos) quando escurece. Não precisa da ESP32 A nem da ligação UART.

## Ligações

| O quê | Ligação |
|---|---|
| LDR | 3V3 → 10 kΩ → **GPIO 34** → LDR → GND |
| TIP120 – base | **GPIO 33** → 1 kΩ → base |
| TIP120 – emissor | GND |
| TIP120 – coletor | perna curta (cátodo) de cada LED branco |
| LEDs brancos | 5V → 100 Ω → perna comprida de cada LED (uma resistência por LED) |

O TIP120, com a parte escrita virada para nós, tem os pinos **B, C, E** da esquerda para a direita.

## Como testar

1. Arduino IDE: **Tools → Board → ESP32 Dev Module**. Se o upload ficar em "Connecting...", carregar no botão **BOOT**.
2. Abrir o Serial Monitor a **9600**.
3. Apontar o valor do LDR em 3 situações: luz da sala, LDR tapado com o dedo, lanterna do telemóvel.
4. Pôr `LIMIAR_APAGA` e `LIMIAR_ACENDE` entre o valor da sala e o valor tapado, com algumas centenas de diferença entre os dois. Exemplo: sala ~1200, tapado ~3600 → 2000 e 2700.
5. Confirmar: tapar → candeeiros acendem; destapar → apagam; mão "a meio" → não piscam.
6. Gravar um vídeo curto (na horizontal) para o vídeo final.

Se o valor **descer** quando se tapa o LDR, o LDR e a resistência estão trocados de lugar.
