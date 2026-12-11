/*
 * Vincy — pulseira — AQUISIÇÃO DE ÁUDIO
 *
 * Entrega blocos de PASSO_QUADRO amostras (16 ms a 16 kHz), em escala de 16 bits.
 *   - Hardware real: microfone digital INMP441 via I2S (driver I2S "legado" do ESP-IDF,
 *     que existe tanto no core Arduino-ESP32 2.x quanto no 3.x).
 *   - Simulação: sons sintéticos (sons_sinteticos.h) disparados por botões + ruído no potenciômetro.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

#if !MODO_SIMULACAO
// =====================================================================
// Microfone INMP441 (I2S)
// =====================================================================
#include <driver/i2s.h>

class FonteAudio {
 public:
  bool iniciar() {
#if PINO_MIC_VDD >= 0
    pinMode(PINO_MIC_VDD, OUTPUT);
    digitalWrite(PINO_MIC_VDD, HIGH);   // liga o microfone (~2,5 mA máx.; um GPIO aguenta com folga)
    delay(100);                         // tempo de partida do INMP441
#endif
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    cfg.sample_rate = TAXA_AMOSTRAGEM;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;   // o INMP441 manda 24 bits numa palavra de 32
    cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;    // pino L/R do microfone no GND
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    cfg.dma_buf_count = 4;
    cfg.dma_buf_len = PASSO_QUADRO;
    cfg.use_apll = false;
    if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;

    i2s_pin_config_t pinos = {};
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4, 4, 0)
    pinos.mck_io_num = I2S_PIN_NO_CHANGE;              // o INMP441 não usa MCLK (evita sair clock no GPIO0)
#endif
    pinos.bck_io_num = PINO_MIC_SCK;
    pinos.ws_io_num = PINO_MIC_WS;
    pinos.data_out_num = I2S_PIN_NO_CHANGE;
    pinos.data_in_num = PINO_MIC_SD;
    if (i2s_set_pin(I2S_NUM_0, &pinos) != ESP_OK) return false;
    i2s_zero_dma_buffer(I2S_NUM_0);
    return true;
  }

  // Bloqueia até chegar um bloco novo (~16 ms).
  void lerBloco(float* destino) {
    size_t lidos = 0;
    i2s_read(I2S_NUM_0, bruto_, sizeof(bruto_), &lidos, portMAX_DELAY);
    int n = lidos / sizeof(int32_t);
    for (int i = 0; i < PASSO_QUADRO; i++) {
      // 24 bits úteis nos bits mais altos: >> 8 dá o valor de 24 bits; / 256 leva à escala de 16 bits
      // sem perder resolução (é float).
      destino[i] = i < n ? (float)(bruto_[i] >> 8) * (GANHO_DIGITAL / 256.0f) : 0.0f;
    }
  }

  // Para o clock do microfone (antes do deep sleep): sem clock o INMP441 entra em modo de espera.
  void parar() {
    i2s_driver_uninstall(I2S_NUM_0);
    pinMode(PINO_MIC_SCK, OUTPUT);
    digitalWrite(PINO_MIC_SCK, LOW);
    pinMode(PINO_MIC_WS, OUTPUT);
    digitalWrite(PINO_MIC_WS, LOW);
#if PINO_MIC_VDD >= 0
    digitalWrite(PINO_MIC_VDD, LOW);                // corta o microfone de vez
    gpio_hold_en((gpio_num_t)PINO_MIC_VDD);         // continua desligado no deep sleep
#endif
  }

  const char* nome() const { return "microfone INMP441 (I2S: SCK=GPIO4, WS=GPIO5, SD=GPIO6)"; }

 private:
  int32_t bruto_[PASSO_QUADRO];
};

#else
// =====================================================================
// Simulação (Wokwi): botões tocam os 5 sons; potenciômetro = ruído de fundo
// =====================================================================
#include "sons_sinteticos.h"

class FonteAudio {
 public:
  bool iniciar() {
    for (int i = 0; i < 5; i++) {
      pinMode(PINOS_SIM_BOTOES[i], INPUT_PULLUP);
      anterior_[i] = HIGH;
    }
    analogReadResolution(12);
    proximo_ = micros();
    return true;
  }

  // Gera um bloco de 16 ms e espera o tempo real correspondente (como o microfone faria).
  void lerBloco(float* destino) {
    lerBotoes();
    float ruido = analogRead(PINO_SIM_RUIDO) * (4000.0f / 4095.0f);
    for (int i = 0; i < PASSO_QUADRO; i++) {
      destino[i] = sint_.proxima() + ruido * gerRuido_.proxima() + 30.0f * gerRuido_.proxima();
    }
    proximo_ += (uint32_t)PASSO_QUADRO * 1000000UL / TAXA_AMOSTRAGEM;
    while ((int32_t)(micros() - proximo_) < 0) delay(1);
    // Se o simulador estiver lento, não tenta "recuperar" o atraso.
    if ((int32_t)(micros() - proximo_) > 100000) proximo_ = micros();
  }

  void parar() {}

  const char* nome() const { return "SIMULACAO (botoes GPIO2/8/9/10/11, ruido no potenciometro GPIO1)"; }

 private:
  sons::Sintetizador sint_;
  sons::Ruido gerRuido_;
  bool anterior_[5];
  uint32_t proximo_;

  void lerBotoes() {
    for (int i = 0; i < 5; i++) {
      bool agora = digitalRead(PINOS_SIM_BOTOES[i]);
      if (agora == LOW && anterior_[i] == HIGH) {   // lido a cada 16 ms: já filtra o repique do botão
        sint_.tocar(i);
        Serial.printf("[sim] tocando %s (ruido %d%%)\n", sons::SONS[i].nome,
                      (int)(analogRead(PINO_SIM_RUIDO) * 100L / 4095));
      }
      anterior_[i] = agora;
    }
  }
};
#endif
