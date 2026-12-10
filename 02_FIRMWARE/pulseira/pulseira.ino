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
 * Arquivos: config.h (pinos, limiares, Wi-Fi, tela), segredos.h (rede de casa; copiar de
 * segredos_exemplo.h), audio.h, dsp.h, classificador.h, vibracao.h, tela.h, rede.h, sons_sinteticos.h.
 * Biblioteca necessária: "Adafruit GFX Library" (Gerenciador de Bibliotecas), por causa da tela.
 *
 * Comandos pelo monitor serial (115200 baud):
 *   1..5  simula o reconhecimento de buzina, sirene, alarme, telefone, porta (vibra, tela e app)
 *   d     liga/desliga o modo diagnóstico (uma linha por quadro: nível, piso, f0, proeminência, nível grave)
 *   b     mostra a tensão da bateria
 *
 * PROVISÓRIO — VALIDAR: limiares do classificador e padrões vibratórios são propostas
 * iniciais; calibrar com os sons reais e com usuários (ver README.md).
 */

// No Wokwi (ou para testar a placa sem microfone), descomente a linha abaixo:
// #define MODO_SIMULACAO 1

#include <Preferences.h>
#include "config.h"
#include "dsp.h"
#include "classificador.h"
#include "vibracao.h"
#include "audio.h"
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

float janela[TAMANHO_FFT];       // últimos 32 ms de áudio
float bloco[PASSO_QUADRO];       // 16 ms novos
bool diagnostico = false;
bool escutaPausada = false;
unsigned long fimVibracaoMs = 0;
bool somAtivo[NUM_EVENTOS] = {true, true, true, true, true};   // o app pode desligar o aviso de um som
unsigned long idEvento = 0;
float bateriaV = 0;
unsigned long ultimaBateriaMs = 0, ultimoStatusMs = 0, ultimaTelaMs = 0;

// ---------------- Bateria ----------------
void atualizarBateria() {
#if LER_BATERIA && !MODO_SIMULACAO
  // GPIO12 é ADC2: com o Wi-Fi ligado a leitura pode falhar (volta 0); nesse caso mantém a última.
  uint32_t mv = analogReadMilliVolts(PINO_BATERIA);
  if (mv > 0) bateriaV = mv * 3.0f / 1000.0f;   // divisor 200 k / 100 k da placa
#endif
}

// ---------------- Status em JSON (para o app) ----------------
String montarStatus() {
  String s = "{\"tipo\":\"status\",\"dispositivo\":\"vincy-pulseira\",\"bateria_v\":";
  s += bateriaV > 0.5f ? String(bateriaV, 2) : String("null");
#if USAR_WIFI
  s += ",\"rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
  s += ",\"ip\":\"" + rede.ip() + "\"";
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
  reprodutor.iniciar(e, millis());
#if USAR_LCD
  tela.mostrarAlerta(e);
#endif
#if USAR_WIFI
  rede.enviar(json);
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
      atualizarBateria();
      Serial.printf("[bateria] %.2f V\n", bateriaV);
    }
  }
}

// Tarefas lentas: bateria, status para o app, tela de repouso.
void tarefasPeriodicas(unsigned long agora) {
  if (agora - ultimaBateriaMs > 10000 || ultimaBateriaMs == 0) {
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
  if (agora - ultimaTelaMs > 500) {
    ultimaTelaMs = agora;
#if USAR_WIFI
    tela.atualizarRepouso(rede.descricao(), rede.ip(), bateriaV, rede.clientesConectados());
#else
    tela.atualizarRepouso("Sem Wi-Fi", "", bateriaV, 0);
#endif
  }
#endif
}

void setup() {
  Serial.begin(115200);
  delay(300);
#if !MODO_SIMULACAO
  setCpuFrequencyMhz(CPU_MHZ);
#endif
  Serial.println();
  Serial.println("Vincy - pulseira. Reconhece buzina, sirene, alarme, telefone e batida na porta.");

  preferencias.begin("vincy", false);
  for (int i = 0; i < NUM_EVENTOS; i++) somAtivo[i] = preferencias.getBool(NOMES_EVENTOS[i], true);

  if (!motor.iniciar()) Serial.println("[ERRO] driver do motor nao respondeu (confira a ligacao do DRV2605L)");
  Serial.printf("Motor: %s\n", motor.nome());

  if (!fonte.iniciar()) Serial.println("[ERRO] nao foi possivel iniciar o microfone (I2S)");
  Serial.printf("Audio: %s\n", fonte.nome());

  atualizarBateria();   // lê antes de ligar o Wi-Fi (ADC2)
#if USAR_LCD
  if (!tela.iniciar()) Serial.println("[ERRO] tela: sem memoria para o quadro");
#endif
#if USAR_WIFI
  rede.montarStatus = montarStatus;
  rede.iniciar(aoReceberComando);
#endif
  Serial.println("Comandos: 1..5 simula um som, d = diagnostico, b = bateria.");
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
