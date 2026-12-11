/*
 * Vincy — PULSEIRA (projeto principal)
 * Plataforma: ESP32-S3 (Waveshare ESP32-S3-Touch-LCD-1.47), Arduino-ESP32 (C++)
 *
 * Fluxo: microfone INMP441 (I2S) -> análise a cada 16 ms (FFT de 512 pontos) ->
 *        classificador de regras (5 sons) -> alerta:
 *          - padrão vibratório próprio de cada som (vibracao.h);
 *          - nome do som na tela, na cor da urgência (tela.h);
 *          - mensagem JSON para o app por Wi-Fi/WebSocket (rede.h) e no monitor serial, ex.:
 *            {"tipo":"evento","id":3,"evento":"sirene","urgencia":"emergencia","t_ms":12345}
 *
 *   Sons: buzina, sirene, alarme, telefone, batida na porta.
 *
 * Bateria (bateria.h): leitura robusta, avisos de bateria fraca (tela, app e vibração própria) e
 * desligamento em deep sleep abaixo de 3,35 V para proteger a Li-Po (a placa não tem proteção).
 *
 * Arquivos: config.h (pinos, limiares, Wi-Fi, tela, bateria), segredos.h (rede de casa; copiar de
 * segredos_exemplo.h), audio.h, dsp.h, classificador.h, vibracao.h, bateria.h, tela.h, rede.h,
 * sons_sinteticos.h.
 * Biblioteca necessária: "Adafruit GFX Library" (Gerenciador de Bibliotecas), por causa da tela.
 *
 * Comandos pelo monitor serial (115200 baud):
 *   1..5  simula o reconhecimento de buzina, sirene, alarme, telefone, porta (vibra, tela e app)
 *   d     liga/desliga o modo diagnóstico (uma linha por quadro: nível, piso, f0, proeminência, nível grave)
 *   b     mostra a bateria (tensão, %, estado)
 *   c3.92 calibra a leitura da bateria com a tensão medida no multímetro (fica salva)
 *   r     mostra o motivo do último reinício e os contadores (diagnóstico de brownout)
 *   s     acende a tela de estado (o mesmo que o botão BOOT)
 *
 * PROVISÓRIO — VALIDAR: limiares do classificador e padrões vibratórios são propostas
 * iniciais; calibrar com os sons reais e com usuários (ver README.md).
 */

// No Wokwi (ou para testar a placa sem microfone), descomente a linha abaixo:
// #define MODO_SIMULACAO 1

#include <Preferences.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "config.h"
#include "dsp.h"
#include "classificador.h"
#include "vibracao.h"
#include "audio.h"
#include "bateria.h"
#if USAR_LCD
#include "tela.h"
#endif
#if USAR_WIFI
#include "rede.h"
#endif

FonteAudio fonte;
AnalisadorEspectral analisador;
Classificador classificador;
ReprodutorVibracao reprodutor;
Motor motor;
#if USAR_LCD
Tela tela;
#endif
#if USAR_WIFI
Rede rede;
#endif
Preferences preferencias;
Bateria bateria;

float janela[TAMANHO_FFT];       // últimos 32 ms de áudio
float bloco[PASSO_QUADRO];       // 16 ms novos
bool diagnostico = false;
bool escutaPausada = false;
unsigned long fimVibracaoMs = 0;
bool somAtivo[NUM_EVENTOS] = {true, true, true, true, true};   // o app pode desligar o aviso de um som
unsigned long idEvento = 0;
EstadoBateria estadoBatAnterior = BAT_DESCONHECIDA;
unsigned long ultimaBateriaMs = 0, ultimoStatusMs = 0, ultimaTelaMs = 0, ultimaGravacaoMs = 0;
bool botaoAnterior = HIGH;
// Diagnóstico de energia (gravado na NVS): motivo do último reinício e contadores.
const char* motivoReset = "?";
uint32_t numBoots = 0, numBrownouts = 0;
float ultimaVAntes = 0;   // última tensão gravada antes deste reinício

const char* nomeReset(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "ligou";
    case ESP_RST_SW:        return "software";
    case ESP_RST_PANIC:     return "erro_firmware";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_DEEPSLEEP: return "acordou_deep_sleep";
    case ESP_RST_BROWNOUT:  return "brownout";
    case ESP_RST_EXT:       return "botao_reset";
    default:                return "outro";
  }
}

// ---------------- Desligamento por bateria ----------------
// Deixa motor e luz de fundo presos em nível baixo e dorme. Acorda a cada
// BATERIA_CHECAR_DORMINDO_S para ver se a bateria foi carregada (setup() decide).
void entrarDeepSleep() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(PINO_MOTOR);
  ledcDetach(LCD_LUZ);
#else
  ledcDetachPin(PINO_MOTOR);
  ledcDetachPin(LCD_LUZ);
#endif
  pinMode(PINO_MOTOR, OUTPUT);
  digitalWrite(PINO_MOTOR, LOW);
  pinMode(LCD_LUZ, OUTPUT);
  digitalWrite(LCD_LUZ, LOW);
  gpio_hold_en((gpio_num_t)PINO_MOTOR);
  gpio_hold_en((gpio_num_t)LCD_LUZ);
  gpio_deep_sleep_hold_en();
  Serial.flush();
  esp_sleep_enable_timer_wakeup((uint64_t)BATERIA_CHECAR_DORMINDO_S * 1000000ULL);
  esp_deep_sleep_start();
}

void desligarPorBateria() {
  float v = bateria.volts();
  Serial.printf("[bateria] %.2f V: desligando para proteger a bateria. Carregue a pulseira.\n", v);
  char json[120];
  snprintf(json, sizeof(json), "{\"tipo\":\"aviso\",\"aviso\":\"bateria_esgotada\",\"bateria_v\":%.2f,\"t_ms\":%lu}", v, millis());
  Serial.println(json);
#if USAR_WIFI
  rede.enviar(json);
  delay(200);
#endif
  preferencias.putFloat("ultima_v", v);
  reprodutor.parar();
  motor.definir(0);
#if USAR_LCD
  tela.mostrarDesligando(v);
#endif
#if USAR_WIFI
  rede.desligar();
#endif
  fonte.parar();
  entrarDeepSleep();
}

// Aviso de bateria fraca/crítica: tela de estado, JSON para o app e (crítica) vibração própria.
void avisarBateria(EstadoBateria e) {
  char json[140];
  snprintf(json, sizeof(json), "{\"tipo\":\"aviso\",\"aviso\":\"bateria_%s\",\"bateria_v\":%.2f,\"bateria_pct\":%d,\"t_ms\":%lu}",
           e == BAT_CRITICA ? "critica" : "fraca", bateria.volts(), bateria.porcentagem(), millis());
  Serial.println(json);
#if USAR_WIFI
  rede.enviar(json);
#endif
#if USAR_LCD
  tela.mostrarEstado();
#endif
  if (e == BAT_CRITICA && !reprodutor.ativo()) reprodutor.iniciarPadrao(&PADRAO_BATERIA, millis(), MOTOR_ATRASO_MS);
}

const char* textoAvisoBateria() {
  switch (bateria.estado()) {
    case BAT_FRACA:   return "BATERIA FRACA";
    case BAT_CRITICA:
    case BAT_DESLIGAR: return "CARREGUE JA";
    default:          return "";
  }
}

// ---------------- Bateria ----------------
// Lê a bateria (fora da vibração, que derruba o VBAT) e reage às mudanças de estado.
void atualizarBateria() {
  if (reprodutor.ativo()) return;
  if (!bateria.ler()) return;
  motor.definirBateria(bateria.volts());
  EstadoBateria e = bateria.estado();
#if USAR_WIFI
  rede.potenciaReduzida(e == BAT_FRACA || e == BAT_CRITICA);
#endif
  if (e == BAT_DESLIGAR) desligarPorBateria();
  if ((e == BAT_FRACA || e == BAT_CRITICA) && e != estadoBatAnterior &&
      (estadoBatAnterior == BAT_DESCONHECIDA || e > estadoBatAnterior)) {
    avisarBateria(e);
  }
  estadoBatAnterior = e;
  // Guarda a última tensão a cada 10 min (para saber, depois de um reinício, como estava a bateria).
  if (millis() - ultimaGravacaoMs > 600000UL || ultimaGravacaoMs == 0) {
    ultimaGravacaoMs = millis();
    preferencias.putFloat("ultima_v", bateria.volts());
  }
}

// ---------------- Status em JSON (para o app) ----------------
String montarStatus() {
  String s = "{\"tipo\":\"status\",\"dispositivo\":\"vincy-pulseira\",\"bateria_v\":";
  s += bateria.volts() > 0.5f ? String(bateria.volts(), 2) : String("null");
  s += ",\"bateria_pct\":" + (bateria.porcentagem() >= 0 ? String(bateria.porcentagem()) : String("null"));
  s += ",\"bateria_estado\":\"" + String(bateria.nomeEstado()) + "\"";
  s += ",\"reset\":\"" + String(motivoReset) + "\",\"boots\":" + String(numBoots) + ",\"brownouts\":" + String(numBrownouts);
#if USAR_WIFI
  s += ",\"rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
  s += ",\"ip\":\"" + rede.ip() + "\",\"rede\":\"" + rede.descricao() + "\"";
#endif
  s += ",\"ativos\":{";
  for (int i = 0; i < NUM_EVENTOS; i++) {
    s += String(i ? "," : "") + "\"" + NOMES_EVENTOS[i] + "\":" + (somAtivo[i] ? "true" : "false");
  }
  s += "},\"t_ms\":" + String(millis()) + "}";
  return s;
}

// ---------------- Alerta ----------------
void alertar(int e, bool teste) {
  char json[160];
  snprintf(json, sizeof(json), "{\"tipo\":\"evento\",\"id\":%lu,\"evento\":\"%s\",\"urgencia\":\"%s\",\"t_ms\":%lu%s}",
           ++idEvento, NOMES_EVENTOS[e], URGENCIA_EVENTOS[e], millis(), teste ? ",\"teste\":true" : "");
  Serial.println(json);
#if USAR_WIFI
  rede.enviar(json);   // primeiro o Wi-Fi; o motor parte MOTOR_ATRASO_MS depois (picos de corrente separados)
#endif
  reprodutor.iniciar(e, millis(), MOTOR_ATRASO_MS);
#if USAR_LCD
  // Bateria crítica: alerta na tela pela metade do tempo (a luz de fundo forte gasta).
  tela.mostrarAlerta(e, bateria.estado() == BAT_CRITICA ? LCD_TEMPO_ALERTA_MS / 2 : LCD_TEMPO_ALERTA_MS);
#endif
}

// Comandos que chegam do app (rede.h).
void aoReceberComando(const char* cmd, int evento, bool valor) {
  if (strcmp(cmd, "testar") == 0 && evento >= 0) {
    alertar(evento, true);
  } else if (strcmp(cmd, "ativar") == 0 && evento >= 0) {
    somAtivo[evento] = valor;
    preferencias.putBool(NOMES_EVENTOS[evento], valor);
    Serial.printf("[app] aviso de %s %s\n", NOMES_EVENTOS[evento], valor ? "ligado" : "desligado");
#if USAR_WIFI
    String s = montarStatus();
    rede.enviar(s.c_str());
#endif
  } else if (strcmp(cmd, "status") == 0) {
#if USAR_WIFI
    String s = montarStatus();
    rede.enviar(s.c_str());
#endif
  }
}

void tratarComandosSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '1' && c <= '5') {
      alertar(c - '1', true);
    } else if (c == 'd') {
      diagnostico = !diagnostico;
      Serial.printf("[diag] %s. Colunas: db piso f0 proeminencia dbGrave\n", diagnostico ? "ligado" : "desligado");
    } else if (c == 'b') {
      bateria.ler();
      Serial.printf("[bateria] %.2f V, %d%%, estado %s\n", bateria.volts(), bateria.porcentagem(), bateria.nomeEstado());
    } else if (c == 'c') {
      float v = Serial.parseFloat();
      bateria.calibrar(v);
    } else if (c == 'r') {
      Serial.printf("[energia] ultimo reinicio: %s | boots %u | brownouts %u | bateria antes: %.2f V\n",
                    motivoReset, numBoots, numBrownouts, ultimaVAntes);
    } else if (c == 's') {
#if USAR_LCD
      tela.mostrarEstado();
#endif
    }
  }
}

// Tarefas lentas: bateria, status para o app, tela.
void tarefasPeriodicas(unsigned long agora) {
  if (agora - ultimaBateriaMs > BATERIA_INTERVALO_MS || ultimaBateriaMs == 0) {
    ultimaBateriaMs = agora;
    atualizarBateria();
  }
#if USAR_WIFI
  rede.atualizar();
  if (agora - ultimoStatusMs > WIFI_STATUS_MS) {
    ultimoStatusMs = agora;
    String s = montarStatus();
    rede.enviar(s.c_str());
  }
#endif
#if USAR_LCD
  // Botão BOOT (GPIO0): acende a tela de estado.
  bool botao = digitalRead(PINO_BOTAO_TELA);
  if (botao == LOW && botaoAnterior == HIGH) tela.mostrarEstado();
  botaoAnterior = botao;
  tela.servico();
  if (agora - ultimaTelaMs > 500) {
    ultimaTelaMs = agora;
#if USAR_WIFI
    tela.atualizarEstado(rede.descricao(), rede.ip(), bateria.volts(), bateria.porcentagem(), textoAvisoBateria(),
                         rede.clientesConectados());
#else
    tela.atualizarEstado("Sem Wi-Fi", "", bateria.volts(), bateria.porcentagem(), textoAvisoBateria(), 0);
#endif
  }
#endif
}

void setup() {
  // Solta os pinos presos durante o deep sleep (motor e luz de fundo).
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)PINO_MOTOR);
  gpio_hold_dis((gpio_num_t)LCD_LUZ);
#if PINO_MIC_VDD >= 0
  gpio_hold_dis((gpio_num_t)PINO_MIC_VDD);
#endif
#if !MODO_SIMULACAO
  setCpuFrequencyMhz(CPU_MHZ);
#endif
  Serial.begin(115200);
  Serial.setTimeout(50);
  esp_reset_reason_t motivo = esp_reset_reason();
  motivoReset = nomeReset(motivo);

  preferencias.begin("vincy", false);
  bateria.iniciar(preferencias);

  // Trava de ligar: com a bateria abaixo de BATERIA_RELIGAR_V, volta a dormir sem ligar o Wi-Fi
  // (evita o liga-desliga e não descarrega mais a Li-Po). Lida antes do Wi-Fi (ADC2 livre).
  if (!bateria.podeLigar()) {
    Serial.printf("[bateria] %.2f V: abaixo de %.2f V, continua desligada\n", bateria.volts(), BATERIA_RELIGAR_V);
#if USAR_LCD
    if (motivo != ESP_RST_DEEPSLEEP && tela.iniciar()) tela.mostrarDesligando(bateria.volts());
#endif
    entrarDeepSleep();
  }

  delay(300);
  Serial.println();
  Serial.println("Vincy - pulseira. Reconhece buzina, sirene, alarme, telefone e batida na porta.");

  // Diagnóstico de energia: contadores na NVS (acordar do deep sleep não conta como boot).
  numBoots = preferencias.getUInt("boots", 0);
  numBrownouts = preferencias.getUInt("brownouts", 0);
  ultimaVAntes = preferencias.getFloat("ultima_v", 0);
  if (motivo != ESP_RST_DEEPSLEEP) preferencias.putUInt("boots", ++numBoots);
  if (motivo == ESP_RST_BROWNOUT) preferencias.putUInt("brownouts", ++numBrownouts);
  Serial.printf("[energia] reinicio: %s | boots %u | brownouts %u | bateria agora %.2f V (antes %.2f V)\n",
                motivoReset, numBoots, numBrownouts, bateria.volts(), ultimaVAntes);
  if (motivo == ESP_RST_BROWNOUT) {
    Serial.println("[energia] ATENCAO: reinicio por queda de tensao (brownout). Veja a secao Bateria do README.");
  }

  for (int i = 0; i < NUM_EVENTOS; i++) somAtivo[i] = preferencias.getBool(NOMES_EVENTOS[i], true);
  pinMode(PINO_BOTAO_TELA, INPUT_PULLUP);

  if (!motor.iniciar()) Serial.println("[ERRO] driver do motor nao respondeu (confira a ligacao do DRV2605L)");
  Serial.printf("Motor: %s\n", motor.nome());

  if (!fonte.iniciar()) Serial.println("[ERRO] nao foi possivel iniciar o microfone (I2S)");
  Serial.printf("Audio: %s\n", fonte.nome());

  motor.definirBateria(bateria.volts());
#if USAR_LCD
  if (!tela.iniciar()) Serial.println("[ERRO] tela: sem memoria para o quadro");
#endif
#if USAR_WIFI
  rede.montarStatus = montarStatus;
  rede.iniciar(aoReceberComando);
#endif
  Serial.println("Comandos: 1..5 simula um som, d = diagnostico, b = bateria, c3.92 = calibra bateria, r = reinicios, s = tela.");
  memset(janela, 0, sizeof(janela));
}

void loop() {
  tratarComandosSerial();

  // 1. Aquisição: espera 16 ms de áudio novo e desliza a janela de 32 ms.
  fonte.lerBloco(bloco);
  memmove(janela, janela + PASSO_QUADRO, sizeof(float) * (TAMANHO_FFT - PASSO_QUADRO));
  memcpy(janela + TAMANHO_FFT - PASSO_QUADRO, bloco, sizeof(bloco));

  // 2. Vibração (atualizada a cada bloco, resolução de 16 ms).
  unsigned long agora = millis();
  bool vibrando = reprodutor.ativo();
  motor.definir(reprodutor.atualizar(agora));
  if (vibrando && !reprodutor.ativo()) fimVibracaoMs = agora;

  tarefasPeriodicas(agora);

#if PAUSAR_ESCUTA_COM_MOTOR
  // Enquanto o motor vibra, o microfone "ouve" a vibração: a escuta fica pausada.
  if (reprodutor.ativo() || agora - fimVibracaoMs < ESPERA_POS_MOTOR_MS) {
    escutaPausada = true;
    return;
  }
  if (escutaPausada) {
    escutaPausada = false;
    classificador.limparHistorico();
  }
#endif

  // 3. Análise e classificação.
  Caracteristicas c = analisador.analisar(janela);
  Evento e = classificador.processar(c);

  if (diagnostico) {
    Serial.printf("%.1f %.1f %.0f %.1f %.1f\n", c.db, classificador.pisoRuidoDb(), c.f0, c.proeminenciaDb, c.dbGrave);
  }

  // 4. Alerta (se o usuário não desligou este som no app).
  if (e != NENHUM && somAtivo[e]) alertar(e, false);
}
