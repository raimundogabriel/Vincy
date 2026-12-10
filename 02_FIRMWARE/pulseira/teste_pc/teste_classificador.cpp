/*
 * Vincy — teste do classificador NO PC (sem placa)
 *
 * Passa os 5 sons sintéticos (os mesmos do gerador) pelo mesmo código de DSP e de
 * classificação do firmware, com várias formas de onda, volumes e níveis de ruído,
 * e mede acertos, confusões e latência. Também roda casos que NÃO devem disparar
 * (só ruído, palmas isoladas, "fala" simulada).
 *
 * Compilar e rodar (qualquer compilador C++11), a partir desta pasta:
 *   g++ -O2 -std=c++11 -I.. teste_classificador.cpp -o teste && ./teste
 */
#include <stdio.h>
#include <vector>
#include "../config.h"
#include "../dsp.h"
#include "../classificador.h"
#include "../sons_sinteticos.h"

struct Deteccao { Evento e; float t; };

// Roda um sinal (função que gera amostras) por 'segundos' e devolve as detecções.
template <typename Gerador>
std::vector<Deteccao> rodar(Gerador gerar, float segundos) {
  static AnalisadorEspectral analisador;
  Classificador cls;
  static float buf[TAMANHO_FFT];
  for (int i = 0; i < TAMANHO_FFT; i++) buf[i] = 0;
  std::vector<Deteccao> det;
  long n = (long)(segundos * TAXA_AMOSTRAGEM);
  for (long i = 0; i < n; i += PASSO_QUADRO) {
    memmove(buf, buf + PASSO_QUADRO, sizeof(float) * (TAMANHO_FFT - PASSO_QUADRO));
    for (int k = 0; k < PASSO_QUADRO; k++) buf[TAMANHO_FFT - PASSO_QUADRO + k] = gerar(i + k);
    Evento e = cls.processar(analisador.analisar(buf));
    if (e != NENHUM) det.push_back({e, (float)(i + PASSO_QUADRO) / TAXA_AMOSTRAGEM});
  }
  return det;
}

int main() {
  const float INICIO = 2.0f;  // segundos de ruído antes do som
  int acertos = 0, casos = 0, falsos = 0;
  int confusao[5][6] = {};    // [som real][detectado; 5 = nada]

  struct Forma { const char* nome; bool senoidal; float duty; };
  const Forma formas[] = {{"quadrada 50%", false, 0.5f}, {"pulso 20%", false, 0.2f}, {"senoide", true, 0.5f}};
  const float amplitudes[] = {8000, 1500};
  const float ruidos[] = {0, 300, 1500, 4000};   // amplitude do ruído uniforme

  printf("=== Sons do gerador (forma x amplitude x ruido) ===\n");
  for (int som = 0; som < 5; som++) {
    for (const Forma& f : formas) {
      for (float amp : amplitudes) {
        for (float r : ruidos) {
          sons::Sintetizador sint;
          sint.amplitude = amp; sint.duty = f.duty; sint.senoidal = f.senoidal;
          sons::Ruido ruido;
          bool iniciado = false;
          long amostraInicio = (long)(INICIO * TAXA_AMOSTRAGEM);
          auto gerar = [&](long i) {
            if (i >= amostraInicio && !iniciado) { sint.tocar(som); iniciado = true; }
            return sint.proxima() + r * ruido.proxima();
          };
          auto det = rodar(gerar, INICIO + 9.0f);
          casos++;
          Evento primeiro = NENHUM; float lat = 0; int extras = 0;
          for (auto& d : det) {
            if (d.t < INICIO) { extras++; continue; }
            if (primeiro == NENHUM) { primeiro = d.e; lat = d.t - INICIO; }
            else if (d.e != som) extras++;
          }
          confusao[som][primeiro == NENHUM ? 5 : primeiro]++;
          if (primeiro == som) acertos++;
          falsos += extras;
          float snr = r > 0 ? 20 * log10f((f.senoidal ? amp / 1.414f : amp) / (r / 1.732f)) : 99;
          if (primeiro != som || extras)
            printf("  %-16s %-12s amp=%5.0f ruido=%4.0f (SNR %4.1f dB): detectou %-16s lat=%.2fs extras=%d\n",
                   sons::SONS[som].nome, f.nome, amp, r, snr,
                   primeiro == NENHUM ? "nada" : NOMES_EVENTOS[primeiro], lat, extras);
        }
      }
    }
  }

  printf("\nMatriz de confusao (linha = som tocado; coluna = primeira deteccao)\n");
  printf("%-16s", "");
  for (int e = 0; e < 5; e++) printf("%9.8s", NOMES_EVENTOS[e]);
  printf("%9s\n", "nada");
  for (int s = 0; s < 5; s++) {
    printf("%-16s", sons::SONS[s].nome);
    for (int e = 0; e < 6; e++) printf("%9d", confusao[s][e]);
    printf("\n");
  }
  printf("Acertos: %d/%d   Deteccoes extras (erradas ou antes do som): %d\n", acertos, casos, falsos);

  // Latência típica (sem ruído, quadrada 50%, amplitude alta)
  printf("\n=== Latencia (quadrada 50%%, sem ruido) ===\n");
  for (int som = 0; som < 5; som++) {
    sons::Sintetizador sint; bool ini = false;
    auto gerar = [&](long i) { if (i >= 16000 && !ini) { sint.tocar(som); ini = true; } return sint.proxima(); };
    auto det = rodar(gerar, 10);
    printf("  %-16s ", sons::SONS[som].nome);
    for (auto& d : det) printf("%s@%.2fs ", NOMES_EVENTOS[d.e], d.t - 1.0f);
    printf("\n");
  }

  // Variantes mais parecidas com os sons reais (não vêm do gerador)
  printf("\n=== Variantes mais realistas (ruido de fundo amp 300) ===\n");
  auto primeiro = [](const std::vector<Deteccao>& d) {
    return d.empty() ? "nada" : NOMES_EVENTOS[d[0].e];
  };
  {
    // Batida real: ruído grave (passa-baixas) com decaimento exponencial rápido, 3 batidas a cada 300 ms.
    sons::Ruido ruido; float lp = 0;
    auto det = rodar([&](long i) {
      long p = i - 16000; float env = 0;
      if (p >= 0 && p < 3 * 4800) { long q = p % 4800; env = expf(-q / 400.0f); }
      lp += 0.15f * (ruido.proxima() - lp);
      return 300.0f * ruido.proxima() + 60000.0f * env * lp; }, 4);
    printf("  batida (ruido grave decaindo, 3x):       %s\n", primeiro(det));
  }
  {
    // Buzina de carro real: dois tons simultâneos (~400 e ~500 Hz), 600 ms.
    sons::Ruido ruido; float f1 = 0, f2 = 0;
    auto det = rodar([&](long i) {
      bool on = i >= 16000 && i < 16000 + 9600;
      f1 += 400.0f / 16000; f2 += 500.0f / 16000;
      return 300.0f * ruido.proxima() + (on ? 4000.0f * (sinf(6.2832f * f1) + sinf(6.2832f * f2)) : 0.0f); }, 4);
    printf("  buzina de dois tons (400+500 Hz):         %s\n", primeiro(det));
  }
  {
    // Sirene "yelp" (varredura rápida: 4 ciclos por segundo).
    sons::Ruido ruido; float fase = 0;
    auto det = rodar([&](long i) {
      if (i < 16000) return 300.0f * ruido.proxima();
      float t = (i - 16000) / 16000.0f; float c = t * 4 - floorf(t * 4);
      float f = 700 + 900 * (c < 0.5f ? 2 * c : 2 - 2 * c);
      fase += f / 16000; fase -= floorf(fase);
      return 300.0f * ruido.proxima() + 6000.0f * sinf(6.2832f * fase); }, 5);
    printf("  sirene \"yelp\" (4 ciclos/s):               %s\n", primeiro(det));
  }

  // Casos que não devem disparar
  printf("\n=== Casos negativos (nao deveriam disparar) ===\n");
  int negativos = 0;
  auto relatar = [&](const char* nome, const std::vector<Deteccao>& det) {
    printf("  %-40s ", nome);
    if (det.empty()) printf("ok\n");
    for (auto& d : det) { printf("%s@%.2fs ", NOMES_EVENTOS[d.e], d.t); negativos++; }
    if (!det.empty()) printf("\n");
  };
  for (float r : {300.0f, 4000.0f}) {
    sons::Ruido ruido;
    char nome[64]; snprintf(nome, sizeof nome, "ruido branco constante (amp %.0f)", r);
    relatar(nome, rodar([&](long) { return r * ruido.proxima(); }, 20));
  }
  {
    sons::Ruido ruido;
    relatar("ruido que aumenta de repente (x10)", rodar([&](long i) {
      return (i < 5 * 16000 ? 300.0f : 3000.0f) * ruido.proxima(); }, 20));
  }
  {
    sons::Ruido ruido;
    relatar("uma palma isolada a cada 2 s", rodar([&](long i) {
      long p = i % 32000; float env = p < 1600 ? expf(-p / 160.0f) : 0;
      return 200.0f * ruido.proxima() + 20000.0f * env * ruido.proxima(); }, 20));
  }
  {
    sons::Ruido ruido;
    relatar("\"fala\": rajadas de ruido de 150 ms a 4 Hz", rodar([&](long i) {
      long p = i % 4000; float env = p < 2400 ? sinf(3.14159f * p / 2400) : 0;
      return 200.0f * ruido.proxima() + 6000.0f * env * ruido.proxima(); }, 20));
  }
  {
    // Tons de 120 ms com frequências variadas (tipo música/notificação): curtos demais para buzina.
    sons::Ruido ruido; float fase = 0;
    relatar("notas curtas variadas (120 ms)", rodar([&](long i) {
      long nota = i / 1920; float f = 300 + (nota * 377) % 1500;
      fase += f / 16000; fase -= floorf(fase);
      return 300.0f * ruido.proxima() + 5000.0f * sinf(6.2832f * fase); }, 20));
  }
  printf("Disparos indevidos nos casos negativos: %d\n", negativos);
  return 0;
}
