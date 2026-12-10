// SmartPark - Sensores ultrassónicos + LCD 16x2 (I2C) + pag WEB no tele + envio para a placa B
// Projeto I
// LCD Keyestudio LCM1602 com módulo I2C (só 4 fios: GND, VCC, SDA, SCL)
// Biblioteca: "LiquidCrystal I2C" (Frank de Brabander) - instalar no Library Manager

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// --- WEB --- bibliotecas do Wi-Fi e do servidor web (já vêm com a placa ESP32)
#include <WiFi.h>
#include <WebServer.h>

#define NUM_LUGARES 4
#define DIST_OCUPADO 5   // abaixo disto há carro (ajustar na maquete)

// pinos I2C do LCD (no ESP32-C6 podemos escolher quaisquer GPIO livres)
#define LCD_SDA 6
#define LCD_SCL 7

// endereço I2C do LCD (normalmente 0x27; se não aparecer nada, experimentar 0x3F)
#define LCD_ENDERECO 0x27

// --- PLACA B --- UART para a placa B: a A só envia, pelo GPIO 5 (liga ao GPIO 16 da B)
#define UART_TX_B 5
#define INTERVALO_ENVIO_B 500   // envia o estado dos lugares de 500 em 500 ms

// --- WEB --- nome e palavra-passe da rede que a ESP32 cria (mínimo 8 caracteres)
#define NOME_REDE "SmartPark"
#define PASSWORD_REDE "smartpark123"

// --- WEB --- gráfico: guarda os lugares livres de 10 em 10 s, 30 valores = últimos 5 min
#define TAMANHO_HISTORICO 30
#define INTERVALO_HISTORICO 10000   // em ms

LiquidCrystal_I2C lcd(LCD_ENDERECO, 16, 2);   // endereço, colunas, linhas

// --- WEB --- servidor web na porta 80 (porta normal das páginas web)
WebServer server(80);

// pinos de cada sensor (posição 0 = lugar 1, posição 1 = lugar 2, ...)
int trigPins[NUM_LUGARES] = {18, 20, 22, 2};
int echoPins[NUM_LUGARES] = {19, 21, 23, 3};

long distancias[NUM_LUGARES];   // última distância de cada lugar
bool ocupado[NUM_LUGARES];      // true = ocupado, false = livre

int sensorAtual = 0;            // qual o sensor que vamos medir a seguir
unsigned long ultimaLeitura = 0;
int ultimosLivres = -1;         // último valor mostrado no LCD

// --- PLACA B --- última vez que enviámos o estado para a placa B
unsigned long ultimoEnvioB = 0;

// --- WEB --- histórico dos lugares livres (o mais antigo na posição 0, o mais recente no fim)
// -1 quer dizer "ainda não há valor" (logo a seguir a ligar a placa)
int historico[TAMANHO_HISTORICO];
unsigned long ultimoHistorico = 0;

// --- WEB --- momento (millis) em que cada lugar ficou ocupado, para mostrar "há X min"
unsigned long ocupadoDesde[NUM_LUGARES];

// --- WEB --- página que aparece no telemóvel (HTML + CSS + JavaScript)
// O R"rawliteral( ... )rawliteral" deixa escrever o HTML tal e qual,
// sem ter de pôr \ antes de cada aspa.
// Mapa do parque visto de cima: "P" verde = livre, carro vermelho = ocupado.
// O logótipo é desenhado em SVG (desenho feito com código), por isso não ocupa quase memória.
const char PAGINA[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SmartPark</title>
<style>
  body { font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
         background: #f1f5f9; color: #1e293b; margin: 0 auto; padding: 16px; max-width: 480px; }
  .cartao { background: white; border-radius: 16px; padding: 16px; margin-top: 12px;
            border: 1px solid #e2e8f0; }
  .etiqueta { font-size: 14px; color: #64748b; }

  /* cabeçalho com o logótipo */
  .cabecalho { display: flex; align-items: center; gap: 12px; }
  .nome { font-size: 26px; font-weight: bold; }
  .smart { color: #1565c0; }
  .park { color: #64b5f6; }
  .slogan { font-size: 14px; color: #64748b; }

  /* resumo dos lugares livres */
  .resumo { display: flex; justify-content: space-between; align-items: center; }
  #numLivres { font-size: 44px; font-weight: bold; color: #1565c0; }
  .total { font-size: 22px; color: #94a3b8; }
  #aviso { font-size: 14px; padding: 6px 14px; border-radius: 20px; }
  .fundoBarra { height: 8px; background: #e2e8f0; border-radius: 10px; margin-top: 12px; }
  #barraLivres { height: 8px; background: #43a047; border-radius: 10px; width: 0%; }

  /* mapa do parque (alcatrão com riscas brancas) */
  #mapa { display: flex; background: #3a3f47; border-radius: 12px; padding: 10px 0; margin-top: 10px;
          border-top: 3px solid #f8fafc; border-bottom: 3px solid #f8fafc; }
  .lugar { flex: 1; height: 120px; border-left: 3px solid #f8fafc; position: relative;
           display: flex; align-items: center; justify-content: center; }
  .lugar:last-child { border-right: 3px solid #f8fafc; }
  .letraP { width: 40px; height: 40px; border-radius: 9px; background: #43a047; color: white;
            font-size: 26px; font-weight: bold; display: flex; align-items: center; justify-content: center; }
  .numero { position: absolute; bottom: 2px; font-size: 13px; color: #cbd5e1; }

  /* lista dos lugares ocupados */
  .linhaOcupado { display: flex; justify-content: space-between; padding: 8px 2px;
                  border-top: 1px solid #f1f5f9; font-size: 14px; }
  .bolaVermelha { display: inline-block; width: 8px; height: 8px; border-radius: 50%;
                  background: #e53935; margin-right: 8px; }
  .cinzento { color: #64748b; }

  /* gráfico */
  .grafico { position: relative; height: 110px; margin-top: 12px; }
  .grelha { position: absolute; top: 0; bottom: 0; left: 0; right: 0;
            display: flex; flex-direction: column; justify-content: space-between; }
  .linhaGrelha { border-top: 1px dashed #e2e8f0; font-size: 11px; color: #94a3b8; height: 0; }
  #barras { position: absolute; top: 0; bottom: 0; left: 16px; right: 0;
            display: flex; align-items: flex-end; gap: 3px; }
  .barra { flex: 1; background: #64b5f6; border-radius: 3px 3px 0 0; }
  .legenda { display: flex; justify-content: space-between; font-size: 12px; color: #94a3b8;
             margin: 16px 0 0 16px; }

  /* estado da ligação à ESP32 */
  .rodape { display: flex; align-items: center; justify-content: center; gap: 6px;
            margin-top: 14px; font-size: 13px; color: #64748b; }
  #bolaLigacao { width: 9px; height: 9px; border-radius: 50%; background: #94a3b8; }
</style>
</head>
<body>

  <!-- cabeçalho: logótipo do projeto -->
  <div class="cabecalho">
    <svg width="58" height="66" viewBox="0 0 58 66">
      <!-- ondas do Wi-Fi -->
      <path d="M30 9 a14 14 0 0 1 20 0" stroke="#64b5f6" stroke-width="3" fill="none" stroke-linecap="round"/>
      <path d="M34 13 a8 8 0 0 1 12 0" stroke="#64b5f6" stroke-width="3" fill="none" stroke-linecap="round"/>
      <circle cx="40" cy="17" r="2" fill="#64b5f6"/>
      <!-- quadrado azul com o P -->
      <rect x="2" y="16" width="44" height="40" rx="8" fill="#1565c0"/>
      <text x="24" y="48" text-anchor="middle" font-family="sans-serif" font-size="34" font-weight="bold" fill="white">P</text>
      <!-- 4 risquinhas por baixo: mostram o estado real dos lugares -->
      <g id="riscas"></g>
    </svg>
    <div>
      <div class="nome"><span class="smart">Smart</span><span class="park">Park</span></div>
      <div class="slogan">estacionamento inteligente</div>
    </div>
  </div>

  <!-- resumo: lugares livres -->
  <div class="cartao">
    <div class="resumo">
      <div>
        <div class="etiqueta">Lugares livres</div>
        <span id="numLivres">-</span><span class="total" id="numTotal"></span>
      </div>
      <div id="aviso"></div>
    </div>
    <div class="fundoBarra"><div id="barraLivres"></div></div>
  </div>

  <!-- mapa do parque -->
  <div class="cartao">
    <div class="etiqueta">Mapa do parque</div>
    <div id="mapa"></div>
    <div id="listaOcupados" style="margin-top: 10px;"></div>
  </div>

  <!-- gráfico dos últimos 5 minutos -->
  <div class="cartao">
    <div class="etiqueta">Lugares livres · últimos 5 min</div>
    <div class="grafico">
      <div class="grelha">
        <div class="linhaGrelha" id="yMax">4</div>
        <div class="linhaGrelha" id="yMeio">2</div>
        <div class="linhaGrelha" style="border-top: 1px solid #cbd5e1;">0</div>
      </div>
      <div id="barras"></div>
    </div>
    <div class="legenda"><span>há 5 min</span><span>agora</span></div>
  </div>

  <!-- estado da ligação -->
  <div class="rodape">
    <span id="bolaLigacao"></span>
    <span id="textoLigacao">A ligar...</span>
  </div>

<script>
  // desenho do carro visto de cima (vermelho = ocupado)
  function desenhoCarro() {
    return '<svg width="40" height="70" viewBox="0 0 40 70">' +
           '<rect x="3" y="2" width="34" height="66" rx="10" fill="#e53935"/>' +       // carroçaria
           '<path d="M8 18 Q20 12 32 18 L30 28 L10 28 Z" fill="#263238"/>' +          // vidro da frente
           '<rect x="10" y="46" width="20" height="8" rx="2" fill="#263238"/>' +      // vidro de trás
           '<rect x="9" y="30" width="22" height="14" rx="3" fill="#c62828"/>' +      // tejadilho
           '<rect x="0" y="20" width="4" height="6" rx="2" fill="#b71c1c"/>' +        // espelho esquerdo
           '<rect x="36" y="20" width="4" height="6" rx="2" fill="#b71c1c"/>' +       // espelho direito
           '</svg>';
  }

  // transforma segundos em "40 s" ou "3 min"
  function textoTempo(segundos) {
    if (segundos < 60) {
      return segundos + ' s';
    }
    return Math.floor(segundos / 60) + ' min';
  }

  // pede o estado à ESP32 e atualiza a página
  function atualizar() {
    fetch('/estado')
      .then(resposta => resposta.json())
      .then(dados => {
        // --- resumo ---
        document.getElementById('numLivres').textContent = dados.livres;
        document.getElementById('numTotal').textContent = ' / ' + dados.total;
        document.getElementById('barraLivres').style.width = (dados.livres * 100 / dados.total) + '%';

        let aviso = document.getElementById('aviso');
        if (dados.livres == 0) {
          aviso.textContent = 'Cheio';
          aviso.style.background = '#ffebee';
          aviso.style.color = '#c62828';
        } else {
          aviso.textContent = 'Há lugares';
          aviso.style.background = '#e8f5e9';
          aviso.style.color = '#2e7d32';
        }

        // --- mapa, lista de ocupados e risquinhas do logótipo ---
        let mapa = '';
        let lista = '';
        let riscas = '';
        for (let i = 0; i < dados.lugares.length; i++) {
          let ocupado = (dados.lugares[i] == 1);

          mapa += '<div class="lugar">';
          if (ocupado) {
            mapa += desenhoCarro();
          } else {
            mapa += '<div class="letraP">P</div>';
          }
          mapa += '<div class="numero">' + (i + 1) + '</div></div>';

          if (ocupado) {
            lista += '<div class="linhaOcupado"><span><span class="bolaVermelha"></span>Lugar ' + (i + 1) +
                     '</span><span class="cinzento">ocupado há ' + textoTempo(dados.tempo[i]) + '</span></div>';
          }

          let cor = ocupado ? '#e53935' : '#43a047';
          riscas += '<rect x="' + (3 + i * 11) + '" y="60" width="9" height="5" rx="2" fill="' + cor + '"/>';
        }
        document.getElementById('mapa').innerHTML = mapa;
        document.getElementById('listaOcupados').innerHTML = lista;
        document.getElementById('riscas').innerHTML = riscas;

        // --- gráfico (-1 = ainda sem valor, fica sem barra) ---
        document.getElementById('yMax').textContent = dados.total;
        document.getElementById('yMeio').textContent = Math.round(dados.total / 2);
        let barras = '';
        for (let i = 0; i < dados.historico.length; i++) {
          let valor = dados.historico[i];
          let altura = 0;
          if (valor >= 0) {
            altura = valor * 100 / dados.total;
          }
          barras += '<div class="barra" style="height:' + altura + '%"></div>';
        }
        document.getElementById('barras').innerHTML = barras;

        // --- ligação OK: bolinha verde ---
        document.getElementById('bolaLigacao').style.background = '#43a047';
        document.getElementById('textoLigacao').textContent =
          'Ligado · atualizado às ' + new Date().toLocaleTimeString();
      })
      .catch(erro => {
        // a ESP32 não respondeu: bolinha vermelha
        document.getElementById('bolaLigacao').style.background = '#e53935';
        document.getElementById('textoLigacao').textContent = 'Sem ligação à ESP32';
      });
  }

  atualizar();                    // primeira vez, logo ao abrir
  setInterval(atualizar, 1000);   // depois, de 1 em 1 segundo
</script>
</body>
</html>
)rawliteral";

long medirDistancia(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long duracao = pulseIn(echo, HIGH, 30000);
  if (duracao == 0) {
    return -1;  // sem eco
  }
  return duracao / 58;
}

// atualiza o LCD só quando o número de lugares livres muda
void atualizarLCD(int livres) {
  if (livres == ultimosLivres) return;
  ultimosLivres = livres;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SmartPark");
  lcd.setCursor(0, 1);
  if (livres <= 0) {
    lcd.print("PARQUE CHEIO");
  } else {
    lcd.print("Livres: ");
    lcd.print(livres);
    lcd.print("/");
    lcd.print(NUM_LUGARES);
  }
}

void mostrarEstado() {
  int livres = 0;
  for (int i = 0; i < NUM_LUGARES; i++) {
    Serial.print("L");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(distancias[i]);
    Serial.print(" cm ");
    if (ocupado[i]) {
      Serial.print("OCUPADO | ");
    } else {
      Serial.print("LIVRE | ");
      livres++;
    }
  }
  Serial.print("Livres: ");
  Serial.print(livres);
  Serial.print("/");
  Serial.println(NUM_LUGARES);

  atualizarLCD(livres);   // mostra no LCD
}

// --- PLACA B --- envia o estado dos 4 lugares numa linha, ex: "1001"
// '1' = ocupado, '0' = livre (posição 0 = lugar 1)
// (não se chama enviarEstado porque esse nome já é da página web)
void enviarParaPlacaB() {
  for (int i = 0; i < NUM_LUGARES; i++) {
    if (ocupado[i]) {
      Serial1.print('1');
    } else {
      Serial1.print('0');
    }
  }
  Serial1.println();   // fim da mensagem (a B lê até ao '\n')
}

// --- WEB --- conta os lugares livres (para enviar para a página e para o gráfico)
int contarLivres() {
  int livres = 0;
  for (int i = 0; i < NUM_LUGARES; i++) {
    if (!ocupado[i]) {
      livres++;
    }
  }
  return livres;
}

// --- WEB --- quando o telemóvel abre http://192.168.4.1/ -> envia a página
void paginaPrincipal() {
  server.send(200, "text/html", PAGINA);
}

// --- WEB --- quando a página pede /estado -> envia só os dados, em JSON
// exemplo: {"livres":2,"total":4,"lugares":[1,0,0,1],"tempo":[125,0,0,40],"historico":[-1,...,3,2]}
void enviarEstado() {
  String json = "{\"livres\":";
  json += contarLivres();
  json += ",\"total\":";
  json += NUM_LUGARES;

  // estado de cada lugar: 1 = ocupado, 0 = livre
  json += ",\"lugares\":[";
  for (int i = 0; i < NUM_LUGARES; i++) {
    if (ocupado[i]) {
      json += "1";
    } else {
      json += "0";
    }
    if (i < NUM_LUGARES - 1) {
      json += ",";
    }
  }
  json += "]";

  // há quantos segundos cada lugar está ocupado (0 se estiver livre)
  json += ",\"tempo\":[";
  for (int i = 0; i < NUM_LUGARES; i++) {
    if (ocupado[i]) {
      json += (millis() - ocupadoDesde[i]) / 1000;
    } else {
      json += "0";
    }
    if (i < NUM_LUGARES - 1) {
      json += ",";
    }
  }
  json += "]";

  // histórico dos lugares livres (para o gráfico)
  json += ",\"historico\":[";
  for (int i = 0; i < TAMANHO_HISTORICO; i++) {
    json += historico[i];
    if (i < TAMANHO_HISTORICO - 1) {
      json += ",";
    }
  }
  json += "]}";

  server.send(200, "application/json", json);
}

// --- WEB --- se pedirem um endereço que não existe
void paginaNaoEncontrada() {
  server.send(404, "text/plain", "Pagina nao encontrada");
}

void setup() {
  Serial.begin(9600);

  // --- PLACA B --- UART1 só para enviar: RX = -1 (não usado), TX = GPIO 5
  Serial1.begin(9600, SERIAL_8N1, -1, UART_TX_B);

  // primeiro dizemos ao ESP32 em que pinos está o I2C, só depois iniciamos o LCD
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();        // liga a luz de fundo

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SmartPark");
  lcd.setCursor(0, 1);
  lcd.print("A iniciar");

  for (int i = 0; i < NUM_LUGARES; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }

  Serial.println("SmartPark - sensores + LCD I2C");

  // --- WEB --- o histórico começa vazio (-1 = ainda sem valor)
  for (int i = 0; i < TAMANHO_HISTORICO; i++) {
    historico[i] = -1;
  }

  // --- WEB --- a ESP32 cria a sua própria rede Wi-Fi (modo Access Point)
  WiFi.softAP(NOME_REDE, PASSWORD_REDE);
  Serial.print("Rede Wi-Fi criada: ");
  Serial.println(NOME_REDE);
  Serial.print("Abrir no telemovel: http://");
  Serial.println(WiFi.softAPIP());   // normalmente 192.168.4.1

  // --- WEB --- diz ao servidor que função chamar para cada endereço
  server.on("/", paginaPrincipal);
  server.on("/estado", enviarEstado);
  server.onNotFound(paginaNaoEncontrada);
  server.begin();
  Serial.println("Servidor web ligado");
}

void loop() {
  // --- WEB --- atende o telemóvel (tem de correr muitas vezes, por isso nada de delay() grandes)
  server.handleClient();

  // mede um sensor de cada vez, de 70 em 70 ms
  if (millis() - ultimaLeitura >= 70) {
    ultimaLeitura = millis();

    long d = medirDistancia(trigPins[sensorAtual], echoPins[sensorAtual]);
    distancias[sensorAtual] = d;

    // --- WEB --- guarda como estava o lugar antes desta medição
    bool estavaOcupado = ocupado[sensorAtual];

    // -1 (sem eco) quer dizer que não há nada perto, logo está livre
    if (d != -1 && d < DIST_OCUPADO) {
      ocupado[sensorAtual] = true;
    } else {
      ocupado[sensorAtual] = false;
    }

    // --- WEB --- se o lugar passou agora de livre para ocupado, começa a contar o tempo
    if (ocupado[sensorAtual] && !estavaOcupado) {
      ocupadoDesde[sensorAtual] = millis();
    }

    sensorAtual++;

    // depois de medir os 4, mostra tudo e volta ao primeiro
    if (sensorAtual == NUM_LUGARES) {
      sensorAtual = 0;
      mostrarEstado();
    }
  }

  // --- PLACA B --- de 500 em 500 ms envia o estado dos lugares para a placa B
  // (envia sempre, mesmo sem mudanças: se a B reiniciar, recebe logo o estado certo)
  if (millis() - ultimoEnvioB >= INTERVALO_ENVIO_B) {
    ultimoEnvioB = millis();
    enviarParaPlacaB();
  }

  // --- WEB --- de 10 em 10 s guarda o nº de lugares livres para o gráfico
  if (millis() - ultimoHistorico >= INTERVALO_HISTORICO) {
    ultimoHistorico = millis();

    // anda com os valores todos uma posição para trás (o mais antigo sai)
    for (int i = 0; i < TAMANHO_HISTORICO - 1; i++) {
      historico[i] = historico[i + 1];
    }
    // o valor de agora entra no fim
    historico[TAMANHO_HISTORICO - 1] = contarLivres();
  }
}