/*
 * Vincy — pulseira — SONS SINTÉTICOS (substituto do microfone na simulação)
 *
 * O Wokwi não simula microfone I2S. No modo de simulação, o próprio firmware gera
 * o áudio, amostra por amostra, com os MESMOS sons do projeto auxiliar
 * (02_FIRMWARE/wokwi/sketch.ino): mesmas frequências, durações e repetições.
 * Assim o classificador roda exatamente como rodaria com o microfone.
 *
 * Código C++ puro (sem Arduino): também é usado pelo teste no PC (teste_pc/).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include "config.h"

namespace sons {

struct Trecho {
  uint16_t freqInicio, freqFim, duracaoMs;   // frequência 0 = silêncio
};

struct Som {
  const char* nome;
  const Trecho* trechos;
  uint8_t numTrechos;
  uint8_t repeticoes;
};

// Tabelas copiadas do gerador (02_FIRMWARE/wokwi/sketch.ino). Se mudar lá, mude aqui.
static const Trecho T_BUZINA[] = {{420, 420, 400}, {0, 0, 150}, {420, 420, 700}, {0, 0, 400}};
static const Trecho T_SIRENE[] = {{650, 1500, 1200}, {1500, 650, 1200}};
static const Trecho T_ALARME[] = {{3100, 3100, 500}, {0, 0, 500}, {3100, 3100, 500}, {0, 0, 500},
                                  {3100, 3100, 500}, {0, 0, 1500}};
static const Trecho T_TELEFONE[] = {{1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                                    {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                                    {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                                    {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                                    {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                                    {0, 0, 600}};
static const Trecho T_PORTA[] = {{180, 120, 50}, {0, 0, 200}, {180, 120, 50}, {0, 0, 200},
                                 {180, 120, 50}, {0, 0, 800}};

#define SONS_N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

static const Som SONS[5] = {
    {"buzina", T_BUZINA, SONS_N(T_BUZINA), 2},
    {"sirene", T_SIRENE, SONS_N(T_SIRENE), 3},
    {"alarme", T_ALARME, SONS_N(T_ALARME), 2},
    {"telefone", T_TELEFONE, SONS_N(T_TELEFONE), 3},
    {"batida_na_porta", T_PORTA, SONS_N(T_PORTA), 2},
};

// Gera um som amostra por amostra (onda quadrada, como o PWM do gerador).
class Sintetizador {
 public:
  float amplitude = 8000.0f;   // escala de 16 bits
  float duty = 0.5f;           // 0,5 = onda quadrada simétrica (volume máximo do gerador)
  bool senoidal = false;       // true = senoide em vez de onda quadrada (usado nos testes)

  void tocar(int indice) {
    som_ = indice;
    trecho_ = 0;
    repeticao_ = 0;
    amostraNoTrecho_ = 0;
  }
  void parar() { som_ = -1; }
  bool tocando() const { return som_ >= 0; }

  float proxima() {
    if (som_ < 0) return 0;
    const Som& s = SONS[som_];
    const Trecho& t = s.trechos[trecho_];
    uint32_t total = (uint32_t)t.duracaoMs * TAXA_AMOSTRAGEM / 1000;
    float y = 0;
    if (t.freqInicio > 0) {
      float f = t.freqInicio + ((float)t.freqFim - t.freqInicio) * amostraNoTrecho_ / total;
      fase_ += f / TAXA_AMOSTRAGEM;
      fase_ -= floorf(fase_);
      if (senoidal) y = amplitude * sinf(2.0f * 3.14159265f * fase_);
      else y = (fase_ < duty) ? amplitude : -amplitude;
    }
    if (++amostraNoTrecho_ >= total) {
      amostraNoTrecho_ = 0;
      if (++trecho_ >= s.numTrechos) {
        trecho_ = 0;
        if (++repeticao_ >= s.repeticoes) som_ = -1;
      }
    }
    return y;
  }

 private:
  int som_ = -1;
  uint8_t trecho_ = 0, repeticao_ = 0;
  uint32_t amostraNoTrecho_ = 0;
  float fase_ = 0;
};

// Ruído pseudoaleatório uniforme em [-1, 1] (rápido, sem depender de bibliotecas).
class Ruido {
 public:
  float proxima() {
    estado_ ^= estado_ << 13;
    estado_ ^= estado_ >> 17;
    estado_ ^= estado_ << 5;
    return (float)(int32_t)estado_ / 2147483648.0f;
  }
 private:
  uint32_t estado_ = 2463534242u;
};

}  // namespace sons
