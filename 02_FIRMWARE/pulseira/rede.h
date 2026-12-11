/*
 * Vincy — pulseira — COMUNICAÇÃO COM O APP (Wi-Fi + JSON)
 *
 * A pulseira é um pequeno servidor na porta 80:
 *   GET /          página de teste: abre no navegador do celular e mostra os alertas ao vivo
 *   GET /status    estado da pulseira em JSON
 *   GET /ws        WebSocket: a pulseira EMPURRA cada alerta na hora (baixa latência)
 *
 * Mensagens da pulseira para o app (texto JSON, uma por mensagem WebSocket):
 *   {"tipo":"evento","id":12,"evento":"sirene","urgencia":"emergencia","t_ms":123456}
 *   {"tipo":"status","bateria_v":3.91,"rssi":-58,"ip":"192.168.0.20","ativos":{...},"t_ms":...}
 * Comandos do app para a pulseira:
 *   {"cmd":"testar","evento":"sirene"}                  vibra e mostra o alerta, sem som
 *   {"cmd":"ativar","evento":"porta","valor":false}     liga/desliga o aviso de um som (fica salvo)
 *   {"cmd":"status"}                                     pede o status na hora
 *
 * Rede: tenta a rede de casa (segredos.h). Se não houver ou não conectar, cria a rede
 * "Vincy-pulseira" (senha em config.h) e fica em http://192.168.4.1.
 *
 * Feito só com o que já vem no core ESP32 (WiFi, mDNS, mbedtls): nenhuma biblioteca extra.
 * PROVISÓRIO: sem autenticação/criptografia (ver README, "Segurança"). Depois, migrar para BLE.
 */
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <mbedtls/sha1.h>
#include <mbedtls/base64.h>
#include <mbedtls/version.h>
#include "config.h"
#include "classificador.h"

#if __has_include("segredos.h")
#include "segredos.h"
#else
#include "segredos_exemplo.h"
#endif

// Nomes curtos aceitos nos comandos do app.
static const char* const NOMES_CURTOS_REDE[NUM_EVENTOS] = {"buzina", "sirene", "alarme", "telefone", "porta"};

  // Página de teste: abre no navegador do celular, conecta no WebSocket e mostra os alertas.

static const char PAGINA_TESTE[] = R"HTML(<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Vincy</title>
<style>body{font-family:sans-serif;margin:0;padding:16px;background:#111;color:#eee}
#alerta{font-size:2.2em;font-weight:bold;padding:24px;border-radius:12px;text-align:center;background:#333;margin:12px 0}
button{font-size:1em;margin:4px;padding:10px 14px;border-radius:8px;border:0}
li{margin:4px 0}small{color:#aaa}</style></head><body>
<h2>Vincy &mdash; pulseira</h2><div id="con">conectando...</div>
<div id="alerta">aguardando sons</div>
<div>Testar vibração:
<button onclick="t('buzina')">Buzina</button><button onclick="t('sirene')">Sirene</button>
<button onclick="t('alarme')">Alarme</button><button onclick="t('telefone')">Telefone</button>
<button onclick="t('porta')">Porta</button></div>
<h3>Histórico</h3><ul id="hist"></ul><small id="st"></small>
<script>
const cores={emergencia:'#c62828',alerta:'#ef6c00',atencao:'#1565c0',rotina:'#2e7d32'};
const nomes={buzina:'BUZINA',sirene:'SIRENE',alarme:'ALARME',telefone:'TELEFONE',batida_na_porta:'PORTA'};
let ws;function con(){ws=new WebSocket('ws://'+location.host+'/ws');
ws.onopen=()=>{con_.textContent='conectado'};ws.onclose=()=>{con_.textContent='desconectado, tentando de novo...';setTimeout(con,2000)};
ws.onmessage=m=>{const d=JSON.parse(m.data);if(d.tipo==='evento'){const a=document.getElementById('alerta');
a.textContent=nomes[d.evento]||d.evento;a.style.background=cores[d.urgencia]||'#333';
if(navigator.vibrate)navigator.vibrate(300);const li=document.createElement('li');
li.textContent=new Date().toLocaleTimeString()+' - '+(nomes[d.evento]||d.evento)+' ('+d.urgencia+')';hist.prepend(li);}
else if(d.tipo==='status'){st.textContent='bateria: '+(d.bateria_v||'?')+' V | sinal: '+(d.rssi||'?')+' dBm'}}}
const con_=document.getElementById('con'),hist=document.getElementById('hist'),st=document.getElementById('st');
function t(e){ws.send(JSON.stringify({cmd:'testar',evento:e}))}con();
</script></body></html>)HTML";

class Rede {
 public:
  typedef void (*FuncComando)(const char* cmd, int evento, bool valor);

  void iniciar(FuncComando aoReceberComando) {
    callback_ = aoReceberComando;
    WiFi.persistent(false);
    WiFi.setHostname(WIFI_NOME_HOST);
    if (strlen(WIFI_REDE) > 0) {
      tentarRedeDeCasa();
    } else {
      criarRedePropria();
    }
  }

  // Chamar a cada volta do loop (não bloqueia).
  void atualizar() {
    unsigned long agora = millis();
    if (estado_ == CONECTANDO) {
      if (WiFi.status() == WL_CONNECTED) {
        WiFi.setSleep(true);   // modem sleep: o rádio dorme entre os beacons do roteador (economiza bateria)
        aplicarPotencia();
        iniciarServidor();
        estado_ = CONECTADO;
        Serial.printf("[wifi] conectado. Abra http://%s ou http://%s.local\n", WiFi.localIP().toString().c_str(), WIFI_NOME_HOST);
      } else if (agora - inicio_ > WIFI_TEMPO_CONEXAO_MS) {
        Serial.println("[wifi] nao conectou na rede de casa");
        criarRedePropria();
      }
      return;
    }
    if (estado_ == CONECTADO) {
      if (WiFi.status() != WL_CONNECTED) {
        // Caiu: o ESP32 tenta reconectar sozinho. Se demorar demais, cria a rede própria.
        if (quedaDesde_ == 0) {
          quedaDesde_ = agora;
          for (auto& c : clientes_) c.stop();
        } else if (agora - quedaDesde_ > WIFI_TEMPO_QUEDA_MS) {
          Serial.println("[wifi] rede de casa sumiu");
          criarRedePropria();
          return;
        }
      } else {
        quedaDesde_ = 0;
      }
    }
    // Rede própria (AP) gasta ~3x mais bateria (o rádio não dorme): com a rede de casa configurada,
    // volta a tentá-la depois de WIFI_AP_TEMPO_MS, desde que nenhum app esteja usando o AP.
    if (estado_ == REDE_PROPRIA && strlen(WIFI_REDE) > 0 && agora - inicio_ > WIFI_AP_TEMPO_MS &&
        clientesConectados() == 0 && WiFi.softAPgetStationNum() == 0) {
      Serial.println("[wifi] tentando a rede de casa de novo");
      tentarRedeDeCasa();
      return;
    }
    if (estado_ == DESLIGADO) return;
    atenderNovaConexao();
    for (auto& c : clientes_) lerDoCliente(c);
  }

  // Bateria fraca: potência de transmissão mínima (picos de corrente menores).
  void potenciaReduzida(bool reduzir) {
    if (reduzir == potenciaReduzida_) return;
    potenciaReduzida_ = reduzir;
    aplicarPotencia();
  }

  // Desliga o rádio (antes do deep sleep).
  void desligar() {
    for (auto& c : clientes_) c.stop();
    WiFi.disconnect(true);
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    estado_ = DESLIGADO;
  }

  bool ativo() const { return estado_ == CONECTADO || estado_ == REDE_PROPRIA; }
  int clientesConectados() {
    int n = 0;
    for (auto& c : clientes_) if (c.connected()) n++;
    return n;
  }
  // Texto curto para a tela.
  String descricao() {
    switch (estado_) {
      case CONECTANDO:   return "Conectando...";
      case CONECTADO:    return WiFi.status() == WL_CONNECTED ? "Wi-Fi de casa" : "Wi-Fi caiu";
      case REDE_PROPRIA: return WIFI_AP_NOME;
      default:           return "Sem Wi-Fi";
    }
  }

  // Envia um texto (JSON) para todos os apps conectados.
  void enviar(const char* json) {
    for (auto& c : clientes_) {
      if (c.connected()) enviarQuadroWs(c, 0x1, (const uint8_t*)json, strlen(json));
    }
  }

  String ip() {
    if (estado_ == REDE_PROPRIA) return WiFi.softAPIP().toString();
    if (estado_ == CONECTADO && WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
    return "";
  }

  // O texto de status é montado pelo programa principal (ele sabe bateria e sons ativos).
  String (*montarStatus)() = nullptr;

 private:
  enum Estado { DESLIGADO, CONECTANDO, CONECTADO, REDE_PROPRIA };
  Estado estado_ = DESLIGADO;
  unsigned long inicio_ = 0, quedaDesde_ = 0;
  bool potenciaReduzida_ = false;

  void tentarRedeDeCasa() {
    for (auto& c : clientes_) c.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_REDE, WIFI_SENHA);
    aplicarPotencia();
    estado_ = CONECTANDO;
    inicio_ = millis();
    quedaDesde_ = 0;
    Serial.printf("[wifi] conectando em \"%s\"...\n", WIFI_REDE);
  }

  // Potência de transmissão menor = picos de corrente menores (o 3,3 V aguenta a bateria mais baixa).
  void aplicarPotencia() {
    if (WiFi.getMode() == WIFI_OFF) return;
    WiFi.setTxPower(potenciaReduzida_ ? WIFI_POTENCIA_BATERIA_FRACA : WIFI_POTENCIA);
  }
  WiFiServer servidor_{WIFI_PORTA};
  WiFiClient clientes_[WIFI_MAX_CLIENTES];
  FuncComando callback_ = nullptr;

  void criarRedePropria() {
    for (auto& c : clientes_) c.stop();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_AP_NOME, WIFI_AP_SENHA);
    aplicarPotencia();
    estado_ = REDE_PROPRIA;
    inicio_ = millis();
    iniciarServidor();
    Serial.printf("[wifi] rede propria \"%s\" (senha %s). Abra http://%s\n", WIFI_AP_NOME, WIFI_AP_SENHA,
                  WiFi.softAPIP().toString().c_str());
  }

  void iniciarServidor() {
    servidor_.begin();
    servidor_.setNoDelay(true);
    MDNS.end();   // reinicia ao trocar entre a rede própria e a rede de casa
    if (MDNS.begin(WIFI_NOME_HOST)) MDNS.addService("http", "tcp", WIFI_PORTA);
  }

  // ---------------- HTTP ----------------
  void atenderNovaConexao() {
    WiFiClient novo = servidor_.available();
    if (!novo) return;
    // Navegadores às vezes abrem conexões "de reserva" sem mandar nada: espera no máximo 100 ms
    // pelo pedido, para não travar a escuta do microfone.
    unsigned long t0 = millis();
    while (!novo.available() && millis() - t0 < 100) delay(2);
    if (!novo.available()) { novo.stop(); return; }
    String linha = novo.readStringUntil('\n');
    String chaveWs;
    bool upgrade = false;
    for (int i = 0; i < 30; i++) {   // cabeçalhos
      String h = novo.readStringUntil('\n');
      h.trim();
      if (h.length() == 0) break;
      String hl = h;
      hl.toLowerCase();
      if (hl.startsWith("sec-websocket-key:")) { chaveWs = h.substring(18); chaveWs.trim(); }
      if (hl.startsWith("upgrade:") && hl.indexOf("websocket") > 0) upgrade = true;
    }

    if (linha.startsWith("GET /ws") && upgrade && chaveWs.length() > 0) {
      int livre = -1;
      for (int i = 0; i < WIFI_MAX_CLIENTES; i++) if (!clientes_[i].connected()) { livre = i; break; }
      if (livre < 0) { responder(novo, "503 Service Unavailable", "text/plain", "cheio"); return; }
      novo.print("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                 "Sec-WebSocket-Accept: ");
      novo.print(aceiteWs(chaveWs));
      novo.print("\r\n\r\n");
      novo.setNoDelay(true);
      clientes_[livre] = novo;
      Serial.printf("[wifi] app conectado (%s)\n", novo.remoteIP().toString().c_str());
      if (montarStatus) { String s = montarStatus(); enviarQuadroWs(clientes_[livre], 0x1, (const uint8_t*)s.c_str(), s.length()); }
    } else if (linha.startsWith("GET /status")) {
      responder(novo, "200 OK", "application/json", montarStatus ? montarStatus() : String("{}"));
    } else if (linha.startsWith("GET / ") || linha.startsWith("GET /index")) {
      responder(novo, "200 OK", "text/html; charset=utf-8", PAGINA_TESTE);
    } else {
      responder(novo, "404 Not Found", "text/plain", "nao encontrado");
    }
  }

  void responder(WiFiClient& c, const char* codigo, const char* tipo, const String& corpo) {
    c.printf("HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nAccess-Control-Allow-Origin: *\r\n"
             "Connection: close\r\n\r\n", codigo, tipo, (unsigned)corpo.length());
    c.print(corpo);
    c.stop();
  }

  // ---------------- WebSocket (RFC 6455, só o necessário) ----------------
  static String aceiteWs(const String& chave) {
    String s = chave + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    uint8_t hash[20];
#if MBEDTLS_VERSION_MAJOR >= 3
    mbedtls_sha1((const uint8_t*)s.c_str(), s.length(), hash);
#else
    mbedtls_sha1_ret((const uint8_t*)s.c_str(), s.length(), hash);
#endif
    uint8_t b64[32];
    size_t n = 0;
    mbedtls_base64_encode(b64, sizeof(b64), &n, hash, sizeof(hash));
    return String((const char*)b64).substring(0, n);
  }

  static void enviarQuadroWs(WiFiClient& c, uint8_t opcode, const uint8_t* dados, size_t n) {
    uint8_t cab[4];
    size_t tamCab = 2;
    cab[0] = 0x80 | opcode;   // FIN + opcode
    if (n < 126) {
      cab[1] = n;
    } else {
      cab[1] = 126;
      cab[2] = n >> 8;
      cab[3] = n & 0xFF;
      tamCab = 4;
    }
    c.write(cab, tamCab);
    if (n) c.write(dados, n);
  }

  void lerDoCliente(WiFiClient& c) {
    if (!c.connected() || c.available() < 2) return;
    uint8_t b0 = c.read(), b1 = c.read();
    uint8_t opcode = b0 & 0x0F;
    size_t n = b1 & 0x7F;
    if (n == 126) { n = (c.read() << 8) | c.read(); }
    else if (n == 127) { c.stop(); return; }           // mensagens enormes não são esperadas
    uint8_t mascara[4] = {0, 0, 0, 0};
    if (b1 & 0x80) c.readBytes(mascara, 4);
    char texto[256];
    size_t lidos = 0;
    unsigned long t0 = millis();
    while (lidos < n && millis() - t0 < 200) {
      if (!c.available()) { delay(1); continue; }
      uint8_t b = c.read() ^ mascara[lidos % 4];
      if (lidos < sizeof(texto) - 1) texto[lidos] = b;
      lidos++;
    }
    texto[lidos < sizeof(texto) - 1 ? lidos : sizeof(texto) - 1] = 0;

    if (opcode == 0x8) { enviarQuadroWs(c, 0x8, nullptr, 0); c.stop(); return; }   // fechar
    if (opcode == 0x9) { enviarQuadroWs(c, 0xA, (const uint8_t*)texto, strlen(texto)); return; }  // ping
    if (opcode == 0x1) tratarComando(texto);
  }

  // Interpretação simples do JSON de comando (sem biblioteca): procura os campos pelo nome.
  void tratarComando(const char* json) {
    if (!callback_) return;
    char cmd[16] = "", evento[24] = "";
    campoTexto(json, "cmd", cmd, sizeof(cmd));
    campoTexto(json, "evento", evento, sizeof(evento));
    int e = -1;
    for (int i = 0; i < NUM_EVENTOS; i++) if (strcmp(evento, NOMES_EVENTOS[i]) == 0 || strcmp(evento, NOMES_CURTOS_REDE[i]) == 0) e = i;
    bool valor = strstr(json, "\"valor\":false") == nullptr && strstr(json, "\"valor\": false") == nullptr;
    callback_(cmd, e, valor);
  }

  static void campoTexto(const char* json, const char* nome, char* saida, size_t max) {
    char chave[24];
    snprintf(chave, sizeof(chave), "\"%s\"", nome);
    const char* p = strstr(json, chave);
    if (!p) return;
    p = strchr(p + strlen(chave), '"');
    if (!p) return;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i < max - 1) saida[i++] = *p++;
    saida[i] = 0;
  }

};
