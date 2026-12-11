/*
 * Vincy — pulseira — BATERIA (leitura confiável e proteção contra descarga profunda)
 *
 * Por que existe: a placa Waveshare não tem circuito de proteção da Li-Po nem chave de
 * subtensão, e o "brownout" do ESP32-S3 só age em ~2,44 V (bem abaixo dos 3,0 V mínimos do chip).
 * Quem protege a bateria e o funcionamento é este arquivo:
 *
 *   NORMAL   >= 3,60 V
 *   FRACA    <  3,60 V  aviso na tela e no app; Wi-Fi com potência mínima
 *   CRITICA  <  3,50 V  aviso com vibração própria; alertas mais curtos na tela
 *   DESLIGAR <  3,35 V  (3 leituras seguidas) tela "carregue", tudo desligado, deep sleep.
 *                       Acorda a cada 5 min e só volta acima de 3,50 V (histerese).
 *
 * Leitura: GPIO12 é ADC2, que o Wi-Fi também usa. No core 2.0.14, quando o Wi-Fi ganha a
 * disputa, analogReadMilliVolts() devolve um valor ABSURDO (não 0). Por isso:
 *   - 16 amostras, descarta as que dão menos de 2,5 V ou mais de 4,5 V na bateria;
 *   - usa a mediana das válidas (precisa de pelo menos metade);
 *   - não lê com o motor ligado (a queda no VBAT falsearia a medida);
 *   - média móvel suave entre leituras.
 * Calibração: medir o VBAT com multímetro e mandar "c<volts>" no monitor serial (ex.: c3.92).
 */
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>
#include "config.h"

enum EstadoBateria { BAT_DESCONHECIDA, BAT_NORMAL, BAT_FRACA, BAT_CRITICA, BAT_DESLIGAR };

static const char* const NOMES_ESTADO_BATERIA[] = {"desconhecida", "normal", "fraca", "critica", "desligar"};

class Bateria {
 public:
  void iniciar(Preferences& pref) {
    pref_ = &pref;
    fator_ = pref.getFloat("bat_fator", 1.0f);
    if (fator_ < 0.8f || fator_ > 1.2f) fator_ = 1.0f;
#if LER_BATERIA && !MODO_SIMULACAO
    analogSetPinAttenuation(PINO_BATERIA, ADC_11db);
#endif
  }

  // Faz uma leitura (≈2 ms). Retorna true se a leitura foi válida.
  bool ler() {
#if LER_BATERIA && !MODO_SIMULACAO
    float v = lerBruto();
    if (v <= 0) return false;
    v *= fator_;
    volts_ = volts_ > 0 ? volts_ * 0.7f + v * 0.3f : v;   // média móvel (a 1ª leitura entra direto)
    atualizarEstado();
    return true;
#else
    return false;
#endif
  }

  float volts() const { return volts_; }
  EstadoBateria estado() const { return estado_; }
  const char* nomeEstado() const { return NOMES_ESTADO_BATERIA[estado_]; }

  // Porcentagem aproximada (curva típica de Li-Po em repouso; só para orientar o usuário).
  int porcentagem() const {
    static const float V[] = {3.35f, 3.50f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int P[]   = {0,     5,     12,    25,    40,    50,    65,    78,    90,    100};
    if (volts_ <= 0) return -1;
    if (volts_ <= V[0]) return 0;
    for (int i = 1; i < 10; i++) {
      if (volts_ <= V[i]) return P[i - 1] + (int)((P[i] - P[i - 1]) * (volts_ - V[i - 1]) / (V[i] - V[i - 1]));
    }
    return 100;
  }

  // Leitura antes de ligar o Wi-Fi (ADC2 livre): decide se pode ligar.
  // Retorna false se a bateria está abaixo de BATERIA_RELIGAR_V (não liga, evita liga-desliga).
  bool podeLigar() {
#if LER_BATERIA && !MODO_SIMULACAO
    float v = lerBruto();
    if (v <= 0) return true;       // sem leitura válida (ex.: sem bateria, só USB): liga
    v *= fator_;
    volts_ = v;
    atualizarEstado();
    return !BATERIA_PROTECAO || v >= BATERIA_RELIGAR_V;
#else
    return true;
#endif
  }

  // Ajusta a leitura para bater com o multímetro.
  void calibrar(float voltsMultimetro) {
#if LER_BATERIA && !MODO_SIMULACAO
    float v = lerBruto();
    if (v <= 0 || voltsMultimetro < 2.5f || voltsMultimetro > 4.5f) {
      Serial.println("[bateria] calibracao falhou (leitura invalida ou valor fora de 2,5-4,5 V)");
      return;
    }
    float f = voltsMultimetro / v;
    if (f < 0.8f || f > 1.2f) {
      Serial.printf("[bateria] fator %.3f fora do esperado; confira o divisor\n", f);
      return;
    }
    fator_ = f;
    volts_ = voltsMultimetro;
    if (pref_) pref_->putFloat("bat_fator", fator_);
    Serial.printf("[bateria] calibrada: fator %.3f\n", fator_);
#endif
  }

 private:
  Preferences* pref_ = nullptr;
  float volts_ = 0, fator_ = 1.0f;
  EstadoBateria estado_ = BAT_DESCONHECIDA;
  int abaixoDesligar_ = 0;

  // Mediana das amostras válidas, em volts na bateria; 0 se não deu para ler.
  float lerBruto() {
    const int N = 16;
    float amostras[N];
    int validas = 0;
    for (int i = 0; i < N; i++) {
      uint32_t mv = analogReadMilliVolts(PINO_BATERIA);
      float v = mv * BATERIA_DIVISOR / 1000.0f;
      if (v >= 2.5f && v <= 4.5f) amostras[validas++] = v;
    }
    if (validas < N / 2) return 0;
    std::nth_element(amostras, amostras + validas / 2, amostras + validas);
    return amostras[validas / 2];
  }

  void atualizarEstado() {
    // Histerese de 0,05 V para não ficar alternando entre dois estados.
    float h = 0.05f;
    switch (estado_) {
      case BAT_DESCONHECIDA: case BAT_NORMAL:
        estado_ = volts_ < BATERIA_CRITICA_V ? BAT_CRITICA : volts_ < BATERIA_FRACA_V ? BAT_FRACA : BAT_NORMAL;
        break;
      case BAT_FRACA:
        if (volts_ >= BATERIA_FRACA_V + h) estado_ = BAT_NORMAL;
        else if (volts_ < BATERIA_CRITICA_V) estado_ = BAT_CRITICA;
        break;
      case BAT_CRITICA:
        if (volts_ >= BATERIA_CRITICA_V + h) estado_ = volts_ >= BATERIA_FRACA_V + h ? BAT_NORMAL : BAT_FRACA;
        break;
      case BAT_DESLIGAR:
        break;
    }
    abaixoDesligar_ = volts_ < BATERIA_DESLIGAR_V ? abaixoDesligar_ + 1 : 0;
    if (BATERIA_PROTECAO && abaixoDesligar_ >= BATERIA_LEITURAS_DESLIGAR) estado_ = BAT_DESLIGAR;
  }
};
