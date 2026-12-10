/*
 * Vincy — pulseira — TELA (LCD 1,47" da placa, controlador JD9853, 172 x 320)
 *
 * - Repouso: "Ouvindo...", estado do Wi-Fi, bateria e apps conectados (luz de fundo fraca).
 * - Alerta: tela inteira na cor da urgência com o nome do som em letras grandes, por 8 s
 *   (luz de fundo forte). A tela complementa a vibração: não a substitui.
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
    return true;
  }

  // Mostra o alerta de um som (por LCD_TEMPO_ALERTA_MS).
  void mostrarAlerta(int evento) {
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
    enviarQuadro();
    brilho(LCD_BRILHO_ALERTA);
    alertaDesde_ = millis();
    emAlerta_ = true;
  }

  // Tela de repouso. Chamar periodicamente; só redesenha quando algo muda.
  //   rede: "Wi-Fi de casa", "Rede propria", "Conectando...", "Sem Wi-Fi"; ip: endereço para o app.
  void atualizarRepouso(const String& rede, const String& ip, float bateriaV, int apps) {
    if (!pronta_) return;
    if (emAlerta_) {
      if (millis() - alertaDesde_ < LCD_TEMPO_ALERTA_MS) return;
      emAlerta_ = false;
      ultimoResumo_ = "";
    }
    char linha[40];
    if (bateriaV > 0.5f) snprintf(linha, sizeof(linha), "Bat %.1fV  Apps %d", bateriaV, apps);
    else snprintf(linha, sizeof(linha), "Apps conectados: %d", apps);
    String resumo = rede + "|" + ip + "|" + linha;
    if (resumo == ultimoResumo_) return;
    ultimoResumo_ = resumo;

    GFXcanvas16& t = *tela_;
    t.fillScreen(0x0000);
    t.setFont(&FreeSansBold12pt7b);
    centralizar("VINCY", 36, 0x07FF);
    t.drawCircle(LCD_LARGURA / 2, 130, 50, 0x4208);
    t.drawCircle(LCD_LARGURA / 2, 130, 35, 0x8410);
    t.fillCircle(LCD_LARGURA / 2, 130, 18, 0x07FF);
    centralizar("Ouvindo...", 215, 0xFFFF);
    t.setFont(&FreeSansBold9pt7b);
    centralizar(rede.c_str(), 258, 0xC618);
    centralizar(ip.c_str(), 282, 0xC618);
    centralizar(linha, 306, 0xC618);
    enviarQuadro();
    brilho(LCD_BRILHO_REPOUSO);
  }

 private:
  GFXcanvas16* tela_ = nullptr;
  bool pronta_ = false, emAlerta_ = false;
  unsigned long alertaDesde_ = 0;
  String ultimoResumo_;
  static const int CANAL_LUZ = 1;   // canal 0 é do motor (core 2.x)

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
