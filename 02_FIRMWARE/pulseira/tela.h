/*
 * Vincy — pulseira — TELA (LCD 1,47" da placa, controlador JD9853, 172 x 320)
 *
 * - Alerta: tela inteira na cor da urgência com o nome do som em letras grandes, por 8 s
 *   (luz de fundo forte). A tela complementa a vibração: não a substitui.
 * - Estado: "Ouvindo...", Wi-Fi, bateria (% e aviso de bateria fraca) e apps conectados.
 *   Aparece por 10 s ao ligar, ao apertar o botão BOOT e quando a bateria fica fraca.
 * - Entre um e outro a tela DORME (luz de fundo 0 e controlador em "sleep in", comando 0x10):
 *   economiza ~7 a 9 mA, cerca de 1,5 h a mais numa bateria de 500 mAh (LCD_DORMIR_REPOUSO).
 *   Acordar leva 120 ms (comando 0x11) e é feito sem travar a escuta.
 *
 * Desenho com a biblioteca Adafruit GFX (instalar pelo Gerenciador de Bibliotecas: "Adafruit GFX Library").
 * O quadro é montado na memória (GFXcanvas16, ~110 kB) e enviado de uma vez por SPI.
 * Sequência de inicialização do JD9853 a partir do exemplo da Waveshare (a mesma usada pelo
 * port da placa no CircuitPython). Pinos conferidos no esquemático da placa.
 */
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include "config.h"
#include "classificador.h"

// Formato: comando, nº de bytes (| 0x80 = depois vem uma pausa em ms), bytes, [pausa].
static const uint8_t JD9853_INICIO[] = {
    0x11, 0x80, 120,                                  // sai do modo sleep
    0xDF, 2, 0x98, 0x53,
    0xB2, 1, 0x23,
    0xB7, 4, 0x00, 0x47, 0x00, 0x6F,
    0xBB, 6, 0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0,
    0xC0, 2, 0x44, 0xA4,
    0xC1, 1, 0x16,
    0xC3, 8, 0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77,
    0xC4, 12, 0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82,
    0xC8, 32, 0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
              0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
    0xD0, 5, 0x04, 0x06, 0x6B, 0x0F, 0x00,
    0xD7, 2, 0x00, 0x30,
    0xE6, 1, 0x14,
    0xDE, 1, 0x01,
    0xB7, 5, 0x03, 0x13, 0xEF, 0x35, 0x35,
    0xC1, 3, 0x14, 0x15, 0xC0,
    0xC2, 2, 0x06, 0x3A,
    0xC4, 2, 0x72, 0x12,
    0xBE, 1, 0x00,
    0xDE, 1, 0x02,
    0xE5, 3, 0x00, 0x02, 0x00,
    0xE5, 3, 0x01, 0x02, 0x00,
    0xDE, 1, 0x00,
    0x35, 1, 0x00,                                    // sinal de "tearing" ligado
    0x3A, 1, 0x05,                                    // 16 bits por pixel (RGB565)
    0xDE, 1, 0x02,
    0xE5, 3, 0x00, 0x02, 0x00,
    0xDE, 1, 0x00,
    0x36, 1, 0x00,                                    // orientação retrato
};

static const char* const NOMES_TELA[NUM_EVENTOS] = {"BUZINA", "SIRENE", "ALARME", "TELEFONE", "PORTA"};
static const char* const URGENCIA_TELA[NUM_EVENTOS] = {"EMERGENCIA", "EMERGENCIA", "ALERTA", "ATENCAO", "ROTINA"};

class Tela {
 public:
  bool iniciar() {
    pinMode(LCD_CS, OUTPUT);
    pinMode(LCD_DC, OUTPUT);
    pinMode(LCD_RST, OUTPUT);
    digitalWrite(LCD_CS, HIGH);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(LCD_LUZ, 5000, 8);
#else
    ledcSetup(CANAL_LUZ, 5000, 8);
    ledcAttachPin(LCD_LUZ, CANAL_LUZ);
#endif
    brilho(0);

    digitalWrite(LCD_RST, LOW);
    delay(20);
    digitalWrite(LCD_RST, HIGH);
    delay(120);

    SPI.begin(LCD_SCK, -1, LCD_MOSI, LCD_CS);
    const uint8_t* p = JD9853_INICIO;
    const uint8_t* fim = JD9853_INICIO + sizeof(JD9853_INICIO);
    while (p < fim) {
      uint8_t cmd = *p++, n = *p++;
      bool pausa = n & 0x80;
      n &= 0x7F;
      comando(cmd, p, n);
      p += n;
      if (pausa) delay(*p++);
    }
#if LCD_INVERTER_CORES
    comando(0x21, nullptr, 0);   // INVON
    delay(10);
#endif
    comando(0x29, nullptr, 0);   // liga o display

    tela_ = new GFXcanvas16(LCD_LARGURA, LCD_ALTURA);
    if (!tela_ || !tela_->getBuffer()) return false;
    pronta_ = true;
    visivelAte_ = millis() + LCD_TEMPO_ESTADO_MS;   // mostra o estado ao ligar
    return true;
  }

  // Mostra o alerta de um som por 'duracaoMs'.
  void mostrarAlerta(int evento, unsigned long duracaoMs = LCD_TEMPO_ALERTA_MS) {
    if (!pronta_) return;
    uint16_t cor = corUrgencia(evento);
    GFXcanvas16& t = *tela_;
    t.fillScreen(cor);
    // Símbolo: círculo com "!" (emergência e alerta) ou com "i" (atenção e rotina).
    bool urgente = (evento == BUZINA || evento == SIRENE || evento == ALARME);
    t.fillCircle(LCD_LARGURA / 2, 80, 46, 0xFFFF);
    t.fillCircle(LCD_LARGURA / 2, 80, 38, cor);
    t.setFont(&FreeSansBold24pt7b);
    centralizar(urgente ? "!" : "i", 97, 0xFFFF);
    textoGrande(NOMES_TELA[evento], 190, 0xFFFF);
    t.setFont(&FreeSansBold12pt7b);
    centralizar(URGENCIA_TELA[evento], 240, 0xFFFF);
    exibir(LCD_BRILHO_ALERTA);
    alertaDesde_ = millis();
    duracaoAlerta_ = duracaoMs;
    emAlerta_ = true;
  }

  // Acende a tela de estado por 'ms' (botão BOOT, bateria fraca...).
  void mostrarEstado(unsigned long ms = LCD_TEMPO_ESTADO_MS) {
    if (!pronta_) return;
    unsigned long ate = millis() + ms;
    if ((long)(ate - visivelAte_) > 0) visivelAte_ = ate;
    if (!emAlerta_) desenharEstado(true);
  }

  // Informa os dados da tela de estado. Chamar a cada ~500 ms; só redesenha se a tela
  // estiver visível e algo tiver mudado.
  //   rede: "Wi-Fi de casa", "Vincy-pulseira", "Conectando...", "Sem Wi-Fi"; ip: endereço para o app;
  //   bateriaV/pct: tensão e % (pct < 0 = sem leitura); aviso: "" ou "BATERIA FRACA" etc.
  void atualizarEstado(const String& rede, const String& ip, float bateriaV, int pct, const char* aviso, int apps) {
    rede_ = rede;
    ip_ = ip;
    if (pct >= 0) snprintf(linhaBat_, sizeof(linhaBat_), "Bateria %d%% (%.2fV)", pct, bateriaV);
    else snprintf(linhaBat_, sizeof(linhaBat_), "Bateria: sem leitura");
    snprintf(aviso_, sizeof(aviso_), "%s", aviso);
    apps_ = apps;
    if (pronta_ && !emAlerta_ && visivel()) desenharEstado(false);
  }

  // Chamar a cada volta do loop: termina de acordar a tela, encerra o alerta e apaga a tela.
  void servico() {
    if (!pronta_) return;
    unsigned long agora = millis();
    if (acordando_ && agora - acordouEm_ >= 120) {
      acordando_ = false;
      comando(0x29, nullptr, 0);   // DISPON
      enviarQuadro();
      brilho(brilhoPendente_);
    }
    if (emAlerta_ && agora - alertaDesde_ >= duracaoAlerta_) {
      emAlerta_ = false;
      ultimoResumo_ = "";
      if (visivel()) desenharEstado(true);
    }
#if LCD_DORMIR_REPOUSO
    if (!emAlerta_ && !dormindo_ && !acordando_ && !visivel()) dormir();
#endif
  }

  // Bateria esgotada: avisa por 3 s e apaga (antes do deep sleep).
  void mostrarDesligando(float bateriaV) {
    if (!pronta_) return;
    GFXcanvas16& t = *tela_;
    t.fillScreen(0x0000);
    t.fillRoundRect(46, 50, 80, 140, 10, 0xC000);
    t.fillRect(70, 38, 32, 14, 0xC000);
    t.fillRoundRect(56, 60, 60, 120, 6, 0x0000);
    t.fillRect(62, 160, 48, 14, 0xC000);
    t.setFont(&FreeSansBold12pt7b);
    centralizar("BATERIA", 235, 0xFFFF);
    centralizar("ESGOTADA", 262, 0xFFFF);
    t.setFont(&FreeSansBold9pt7b);
    char l[24];
    snprintf(l, sizeof(l), "%.2f V - carregue", bateriaV);
    centralizar(l, 298, 0xC618);
    if (dormindo_) {
      comando(0x11, nullptr, 0);
      delay(120);
      dormindo_ = false;
    }
    acordando_ = false;
    comando(0x29, nullptr, 0);
    enviarQuadro();
    brilho(40);
    delay(3000);
    dormir();
  }

  // Luz de fundo 0 e controlador em "sleep in" (consumo de µA).
  void dormir() {
    if (!pronta_ || dormindo_) return;
    brilho(0);
    comando(0x28, nullptr, 0);   // DISPOFF
    comando(0x10, nullptr, 0);   // SLPIN
    dormindo_ = true;
    acordando_ = false;
  }

 private:
  GFXcanvas16* tela_ = nullptr;
  bool pronta_ = false, emAlerta_ = false, dormindo_ = false, acordando_ = false;
  unsigned long alertaDesde_ = 0, duracaoAlerta_ = LCD_TEMPO_ALERTA_MS, visivelAte_ = 0, acordouEm_ = 0;
  int brilhoPendente_ = 0, apps_ = 0;
  String ultimoResumo_, rede_, ip_;
  char linhaBat_[32] = "", aviso_[24] = "";
  static const int CANAL_LUZ = 1;   // canal 0 é do motor (core 2.x)

  bool visivel() const {
#if LCD_DORMIR_REPOUSO
    return (long)(visivelAte_ - millis()) > 0;
#else
    return true;
#endif
  }

  // Mostra o quadro montado; se a tela estiver dormindo, acorda sem travar (120 ms em servico()).
  void exibir(int pctBrilho) {
    if (dormindo_) {
      comando(0x11, nullptr, 0);   // SLPOUT
      dormindo_ = false;
      acordando_ = true;
      acordouEm_ = millis();
    }
    brilhoPendente_ = pctBrilho;
    if (acordando_) return;
    enviarQuadro();
    brilho(pctBrilho);
  }

  void desenharEstado(bool forcar) {
    char linhaApps[24];
    snprintf(linhaApps, sizeof(linhaApps), "Apps conectados: %d", apps_);
    String resumo = rede_ + "|" + ip_ + "|" + linhaBat_ + "|" + aviso_ + "|" + linhaApps;
    if (!forcar && resumo == ultimoResumo_) return;
    ultimoResumo_ = resumo;

    GFXcanvas16& t = *tela_;
    t.fillScreen(0x0000);
    t.setFont(&FreeSansBold12pt7b);
    centralizar("VINCY", 32, 0x07FF);
    t.drawCircle(LCD_LARGURA / 2, 110, 46, 0x4208);
    t.drawCircle(LCD_LARGURA / 2, 110, 32, 0x8410);
    t.fillCircle(LCD_LARGURA / 2, 110, 16, 0x07FF);
    centralizar("Ouvindo...", 190, 0xFFFF);
    t.setFont(&FreeSansBold9pt7b);
    if (aviso_[0]) {
      t.fillRect(0, 202, LCD_LARGURA, 26, 0xC000);
      centralizar(aviso_, 221, 0xFFFF);
    }
    centralizar(rede_.c_str(), 248, 0xC618);
    centralizar(ip_.c_str(), 268, 0xC618);
    centralizar(linhaBat_, 290, aviso_[0] ? 0xFD20 : 0xC618);
    centralizar(linhaApps, 312, 0xC618);
    exibir(LCD_BRILHO_REPOUSO);
  }

  static uint16_t corUrgencia(int e) {
    switch (e) {
      case BUZINA: case SIRENE: return 0xC000;   // vermelho
      case ALARME:              return 0xFB00;   // laranja
      case TELEFONE:            return 0x0298;   // azul
      default:                  return 0x0400;   // verde
    }
  }

  void brilho(int pct) {
    uint32_t v = (uint32_t)pct * 255 / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(LCD_LUZ, v);
#else
    ledcWrite(CANAL_LUZ, v);
#endif
  }

  void centralizar(const char* s, int y, uint16_t cor) {
    int16_t x1, y1;
    uint16_t w, h;
    tela_->getTextBounds(s, 0, y, &x1, &y1, &w, &h);
    tela_->setTextColor(cor);
    tela_->setCursor((LCD_LARGURA - (int)w) / 2 - x1, y);
    tela_->print(s);
  }

  // Usa a maior fonte em que o nome cabe na largura da tela.
  void textoGrande(const char* s, int y, uint16_t cor) {
    const GFXfont* fontes[] = {&FreeSansBold24pt7b, &FreeSansBold18pt7b, &FreeSansBold12pt7b};
    for (const GFXfont* f : fontes) {
      tela_->setFont(f);
      int16_t x1, y1;
      uint16_t w, h;
      tela_->getTextBounds(s, 0, y, &x1, &y1, &w, &h);
      if (w <= LCD_LARGURA - 8) break;
    }
    centralizar(s, y, cor);
  }

  void comando(uint8_t cmd, const uint8_t* dados, uint8_t n) {
    SPI.beginTransaction(SPISettings(LCD_SPI_HZ, MSBFIRST, SPI_MODE0));
    digitalWrite(LCD_CS, LOW);
    digitalWrite(LCD_DC, LOW);
    SPI.write(cmd);
    if (n) {
      digitalWrite(LCD_DC, HIGH);
      SPI.writeBytes(dados, n);
    }
    digitalWrite(LCD_CS, HIGH);
    SPI.endTransaction();
  }

  // Envia o quadro inteiro (172 x 320 x 2 bytes ≈ 110 kB; ~25 ms a 40 MHz).
  void enviarQuadro() {
    uint16_t x0 = LCD_DESLOC_COLUNA, x1 = LCD_DESLOC_COLUNA + LCD_LARGURA - 1;
    uint16_t y1 = LCD_ALTURA - 1;
    uint8_t caset[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t raset[4] = {0, 0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    comando(0x2A, caset, 4);
    comando(0x2B, raset, 4);
    SPI.beginTransaction(SPISettings(LCD_SPI_HZ, MSBFIRST, SPI_MODE0));
    digitalWrite(LCD_CS, LOW);
    digitalWrite(LCD_DC, LOW);
    SPI.write(0x2C);   // escrever na memória
    digitalWrite(LCD_DC, HIGH);
    SPI.writePixels(tela_->getBuffer(), LCD_LARGURA * LCD_ALTURA * 2);   // writePixels já inverte os bytes (RGB565)
    digitalWrite(LCD_CS, HIGH);
    SPI.endTransaction();
  }
};
