/*
 * Vincy — pulseira — PROCESSAMENTO DE SINAL
 *
 * A cada 16 ms analisa os últimos 32 ms de áudio (512 amostras a 16 kHz) e extrai:
 *   - nível em dB;
 *   - frequência fundamental (f0), com correção de harmônicos;
 *   - planicidade espectral (perto de 0 = tom puro; perto de 1 = ruído);
 *   - centroide espectral (sons graves têm centroide baixo).
 *
 * Código C++ puro (sem Arduino), para poder ser testado no PC (teste_pc/).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include "config.h"

struct Caracteristicas {
  float db;          // nível do quadro (dB relativo a amplitude 1 em escala de 16 bits)
  float f0;          // frequência fundamental estimada (Hz)
  float planicidade; // 0..1
  float proeminenciaDb; // pico do espectro acima da mediana (dB): alto = tom claro, mesmo com ruído
  float centroide;   // Hz
  float dbGrave;     // nível só da faixa grave (90–1000 Hz), usado para achar batidas no meio do ruído
};

class AnalisadorEspectral {
 public:
  AnalisadorEspectral() {
    const float PI_F = 3.14159265f;
    for (int i = 0; i < TAMANHO_FFT; i++) {
      janela_[i] = 0.5f - 0.5f * cosf(2.0f * PI_F * i / (TAMANHO_FFT - 1));
    }
    for (int i = 0; i < TAMANHO_FFT / 2; i++) {
      cos_[i] = cosf(2.0f * PI_F * i / TAMANHO_FFT);
      sen_[i] = -sinf(2.0f * PI_F * i / TAMANHO_FFT);
    }
    binMin_ = (int)(FAIXA_MIN_HZ / RESOLUCAO_HZ);
    binMax_ = (int)(FAIXA_MAX_HZ / RESOLUCAO_HZ);
    if (binMin_ < 2) binMin_ = 2;
    if (binMax_ > TAMANHO_FFT / 2 - 3) binMax_ = TAMANHO_FFT / 2 - 3;
  }

  // amostras: TAMANHO_FFT amostras em escala de 16 bits (±32768), da mais antiga para a mais nova.
  Caracteristicas analisar(const float* amostras) {
    Caracteristicas c;

    // Nível (RMS) e remoção da componente contínua.
    float media = 0;
    for (int i = 0; i < TAMANHO_FFT; i++) media += amostras[i];
    media /= TAMANHO_FFT;
    float energia = 0;
    for (int i = 0; i < TAMANHO_FFT; i++) {
      float x = amostras[i] - media;
      energia += x * x;
      re_[i] = x * janela_[i];
      im_[i] = 0;
    }
    float rms = sqrtf(energia / TAMANHO_FFT);
    c.db = 20.0f * log10f(rms + 1e-3f);

    fft();
    for (int k = 0; k <= TAMANHO_FFT / 2; k++) pot_[k] = re_[k] * re_[k] + im_[k] * im_[k];

    // Pico, total, centroide e planicidade na faixa de interesse.
    int kPico = binMin_;
    float total = 0, somaFreq = 0, somaLog = 0, grave = 0;
    for (int k = binMin_; k <= binMax_; k++) {
      float p = pot_[k] + 1e-6f;
      total += p;
      if (k * RESOLUCAO_HZ <= 1000.0f) grave += p;
      somaFreq += p * k * RESOLUCAO_HZ;
      somaLog += logf(p);
      if (pot_[k] > pot_[kPico]) kPico = k;
    }
    int n = binMax_ - binMin_ + 1;
    float mediaAritmetica = total / n;
    float mediaGeometrica = expf(somaLog / n);
    c.planicidade = mediaGeometrica / mediaAritmetica;
    c.centroide = somaFreq / total;
    // Mesma escala de c.db: a soma de |X|^2 da janela de Hann vira RMS com o fator 8/(3*N^2) (Parseval).
    c.dbGrave = 10.0f * log10f(grave * 2.0f * 8.0f / (3.0f * TAMANHO_FFT * TAMANHO_FFT) + 1e-6f);

    // Proeminência do pico em relação à mediana do espectro: separa tom de ruído
    // mesmo quando o ruído é mais forte que o tom no total (o tom fica concentrado em poucos bins).
    for (int k = binMin_; k <= binMax_; k++) tmp_[k - binMin_] = pot_[k];
    std::nth_element(tmp_, tmp_ + n / 2, tmp_ + n);
    c.proeminenciaDb = 10.0f * log10f((pot_[kPico] + 1e-6f) / (tmp_[n / 2] + 1e-6f));

    // Correção de harmônico: se houver energia forte em k/2 ou k/3, o pico era um harmônico.
    int kFund = kPico;
    for (int d = 3; d >= 2; d--) {
      int alvo = (int)roundf((float)kPico / d);
      if (alvo < binMin_) continue;
      int kMelhor = alvo;
      for (int k = alvo - 1; k <= alvo + 1; k++) {
        if (k >= binMin_ && pot_[k] > pot_[kMelhor]) kMelhor = k;
      }
      if (pot_[kMelhor] >= 0.25f * pot_[kPico] && ehPicoLocal(kMelhor)) {
        kFund = kMelhor;
        break;
      }
    }
    c.f0 = interpolarPico(kFund) * RESOLUCAO_HZ;
    return c;
  }

  static constexpr float RESOLUCAO_HZ = (float)TAXA_AMOSTRAGEM / TAMANHO_FFT;

 private:
  float janela_[TAMANHO_FFT];
  float cos_[TAMANHO_FFT / 2], sen_[TAMANHO_FFT / 2];
  float re_[TAMANHO_FFT], im_[TAMANHO_FFT];
  float pot_[TAMANHO_FFT / 2 + 1];
  float tmp_[TAMANHO_FFT / 2 + 1];
  int binMin_, binMax_;

  bool ehPicoLocal(int k) const { return pot_[k] >= pot_[k - 1] && pot_[k] >= pot_[k + 1]; }

  // Interpolação parabólica do pico (melhora a resolução além de 31,25 Hz).
  float interpolarPico(int k) const {
    float a = logf(pot_[k - 1] + 1e-6f), b = logf(pot_[k] + 1e-6f), g = logf(pot_[k + 1] + 1e-6f);
    float den = a - 2 * b + g;
    float desloc = (fabsf(den) > 1e-9f) ? 0.5f * (a - g) / den : 0;
    if (desloc > 0.5f) desloc = 0.5f;
    if (desloc < -0.5f) desloc = -0.5f;
    return k + desloc;
  }

  // FFT complexa radix-2, in-place.
  void fft() {
    const int N = TAMANHO_FFT;
    for (int i = 1, j = 0; i < N; i++) {
      int bit = N >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) {
        float t = re_[i]; re_[i] = re_[j]; re_[j] = t;
        t = im_[i]; im_[i] = im_[j]; im_[j] = t;
      }
    }
    for (int tam = 2; tam <= N; tam <<= 1) {
      int passo = N / tam;
      for (int i = 0; i < N; i += tam) {
        for (int j = 0; j < tam / 2; j++) {
          float wr = cos_[j * passo], wi = sen_[j * passo];
          int a = i + j, b = i + j + tam / 2;
          float xr = re_[b] * wr - im_[b] * wi;
          float xi = re_[b] * wi + im_[b] * wr;
          re_[b] = re_[a] - xr; im_[b] = im_[a] - xi;
          re_[a] += xr;         im_[a] += xi;
        }
      }
    }
  }
};
