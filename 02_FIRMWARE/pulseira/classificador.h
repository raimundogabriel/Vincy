/*
 * Vincy — pulseira — CLASSIFICADOR DOS 5 SONS (regras)
 *
 * Recebe as características de cada quadro (16 ms) e guarda ~4 s de histórico.
 * A cada quadro, cinco detectores procuram o "formato" de cada som no histórico:
 *
 *   Buzina   tom grave (250–650 Hz) e estável por >= 320 ms
 *   Sirene   tom de 450–2200 Hz que varre >= 300 Hz de forma contínua por >= 800 ms
 *   Alarme   >= 2 bipes agudos (2,4–4,5 kHz) ou um apito contínuo >= 800 ms
 *   Telefone trinado: em 1 s, tom de 0,9–2,2 kHz com >= 6 saltos de frequência
 *   Porta    >= 3 impulsos curtos (<= 130 ms) espaçados de 100 a 800 ms
 *
 * Regras simples e explicáveis, fáceis de ajustar no config.h. É um ponto de partida:
 * os limiares precisam ser calibrados com os sons reais (ver README, "Calibração").
 *
 * Código C++ puro (sem Arduino), para poder ser testado no PC (teste_pc/).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "config.h"
#include "dsp.h"

enum Evento : int8_t {
  NENHUM = -1,
  BUZINA = 0,
  SIRENE = 1,
  ALARME = 2,
  TELEFONE = 3,
  PORTA = 4,
  NUM_EVENTOS = 5
};

static const char* const NOMES_EVENTOS[NUM_EVENTOS] = {"buzina", "sirene", "alarme", "telefone", "batida_na_porta"};
static const char* const URGENCIA_EVENTOS[NUM_EVENTOS] = {"emergencia", "emergencia", "alerta", "atencao", "rotina"};

class Classificador {
 public:
  static const int HISTORICO = 256;  // quadros (~4,1 s)

  Classificador() { reiniciar(); }

  void reiniciar() {
    total_ = 0;
    pisoDb_ = 0;
    pisoIniciado_ = false;
    pisoGraveDb_ = 0;
    pisoGraveIniciado_ = false;
    numImpulsos_ = 0;
    impulsoAberto_ = false;
    limparHistorico();
    for (int e = 0; e < NUM_EVENTOS; e++) ultimoDisparo_[e] = -100000;
  }

  // Descarta o histórico (usado ao voltar de uma pausa, para não reaproveitar sons antigos).
  void limparHistorico() {
    memset(hist_, 0, sizeof(hist_));
    validos_ = 0;
    numImpulsos_ = 0;
    impulsoAberto_ = false;
  }

  float pisoRuidoDb() const { return pisoDb_; }

  // Processa um quadro. Retorna o evento reconhecido neste quadro (ou NENHUM).
  Evento processar(const Caracteristicas& c) {
    atualizarPiso(c.db);
    Quadro q;
    q.db = c.db;
    q.f0 = c.f0;
    q.ativo = c.db > pisoDb_ + LIMIAR_ATIVO_DB;
    q.tonal = c.db > pisoDb_ + LIMIAR_TONAL_DB && c.proeminenciaDb >= LIMIAR_PROEMINENCIA_DB;
    q.centroide = c.centroide;
    q.dbGrave = c.dbGrave;
    atualizarPisoGrave(c.dbGrave);
    hist_[total_ % HISTORICO] = q;
    total_++;
    if (validos_ < HISTORICO) validos_++;

    detectarImpulso();

    // Ordem = prioridade (emergência primeiro).
    static const Evento ORDEM[NUM_EVENTOS] = {SIRENE, BUZINA, ALARME, TELEFONE, PORTA};
    for (int i = 0; i < NUM_EVENTOS; i++) {
      Evento e = ORDEM[i];
      if (total_ - ultimoDisparo_[e] < quadros(ESPERA_MESMO_SOM_MS)) continue;
      if (detectar(e)) {
        ultimoDisparo_[e] = total_;
        limparHistorico();
        return e;
      }
    }
    return NENHUM;
  }

 private:
  struct Quadro {
    float db, f0, centroide, dbGrave;
    bool ativo, tonal;
  };

  // Um trecho = sequência de quadros tonais dentro de uma faixa de frequência.
  struct Trecho {
    int inicio, fim;         // idade em quadros (0 = quadro atual); inicio >= fim
    int quadros;             // quadros tonais dentro do trecho
    float fMin, fMax;
    int saltos;              // mudanças bruscas de frequência entre quadros vizinhos
    int passos;
  };

  Quadro hist_[HISTORICO];
  long total_;
  int validos_;
  float pisoDb_, pisoGraveDb_;
  bool pisoIniciado_, pisoGraveIniciado_;
  long ultimoDisparo_[NUM_EVENTOS];

  // Batida na porta
  static const int MAX_IMPULSOS = 8;
  long impulsos_[MAX_IMPULSOS];
  int numImpulsos_;
  bool impulsoAberto_;
  long inicioImpulso_;
  float picoImpulso_;
  bool graveNoPico_;
  static const int MAX_NIVEIS = 12;
  float niveis_[MAX_NIVEIS];
  int numNiveis_;

  static int quadros(int ms) { return (ms + MS_POR_QUADRO - 1) / MS_POR_QUADRO; }

  const Quadro& idade(int i) const { return hist_[(total_ - 1 - i) % HISTORICO]; }

  // Piso de ruído: desce rápido, sobe devagar (acompanha o ambiente sem "engolir" os sons).
  void atualizarPiso(float db) {
    if (!pisoIniciado_) { pisoDb_ = db; pisoIniciado_ = true; return; }
    if (db < pisoDb_) pisoDb_ += 0.2f * (db - pisoDb_);
    else if (db < pisoDb_ + LIMIAR_ATIVO_DB) pisoDb_ += 0.01f * (db - pisoDb_);
    else pisoDb_ += 0.001f * (db - pisoDb_);
  }

  void atualizarPisoGrave(float db) {
    if (!pisoGraveIniciado_) { pisoGraveDb_ = db; pisoGraveIniciado_ = true; return; }
    if (db < pisoGraveDb_) pisoGraveDb_ += 0.2f * (db - pisoGraveDb_);
    else if (db < pisoGraveDb_ + LIMIAR_ATIVO_DB) pisoGraveDb_ += 0.01f * (db - pisoGraveDb_);
    else pisoGraveDb_ += 0.001f * (db - pisoGraveDb_);
  }

  bool naFaixa(const Quadro& q, float fmin, float fmax) const {
    return q.tonal && q.f0 >= fmin && q.f0 <= fmax;
  }

  // Lista os trechos tonais na faixa [fmin, fmax] dentro da janela (em quadros),
  // tolerando até maxFalha quadros fora da faixa no meio. Retorna quantos achou.
  int listarTrechos(int janela, float fmin, float fmax, int maxFalha, float saltoHz, Trecho* saida, int maxSaida) const {
    if (janela > validos_) janela = validos_;
    int n = 0;
    bool aberto = false;
    Trecho t = {};
    int falhas = 0;
    float fAnterior = 0;
    for (int i = janela - 1; i >= 0; i--) {   // do mais antigo para o mais novo
      const Quadro& q = idade(i);
      if (naFaixa(q, fmin, fmax)) {
        if (!aberto) {
          t = {};
          t.inicio = i; t.fMin = t.fMax = q.f0;
          aberto = true;
        } else {
          t.passos++;
          if (fabsf(q.f0 - fAnterior) > saltoHz) t.saltos++;
        }
        t.fim = i;
        t.quadros++;
        if (q.f0 < t.fMin) t.fMin = q.f0;
        if (q.f0 > t.fMax) t.fMax = q.f0;
        fAnterior = q.f0;
        falhas = 0;
      } else if (aberto && ++falhas > maxFalha) {
        if (n < maxSaida) saida[n++] = t;
        aberto = false;
      }
    }
    if (aberto && n < maxSaida) saida[n++] = t;
    return n;
  }

  static int duracao(const Trecho& t) { return t.inicio - t.fim + 1; }

  bool detectar(Evento e) {
    switch (e) {
      case BUZINA:   return detectarBuzina();
      case SIRENE:   return detectarSirene();
      case ALARME:   return detectarAlarme();
      case TELEFONE: return detectarTelefone();
      case PORTA:    return detectarPorta();
      default:       return false;
    }
  }

  bool detectarBuzina() const {
    // Olha só os últimos BUZINA_MIN_MS: o tom precisa ocupar a janela inteira e ficar estável
    // (o quadro de início do som, que mistura silêncio e tom, fica de fora).
    int janela = quadros(BUZINA_MIN_MS);
    if (validos_ < janela) return false;
    Trecho t[8];
    int n = listarTrechos(janela, BUZINA_FMIN, BUZINA_FMAX, 1, 1e9f, t, 8);
    if (n != 1) return false;
    const Trecho& u = t[0];
    return u.fim <= 1 && u.inicio >= janela - 2 && (u.fMax - u.fMin) <= BUZINA_VARIACAO_HZ;
  }

  bool detectarSirene() const {
    Trecho t[8];
    int n = listarTrechos(quadros(SIRENE_MIN_MS) * 3, SIRENE_FMIN, SIRENE_FMAX, 3, 200.0f, t, 8);
    if (n == 0) return false;
    const Trecho& u = t[n - 1];
    if (u.fim > 1 || duracao(u) < quadros(SIRENE_MIN_MS)) return false;
    if (u.fMax - u.fMin < SIRENE_VARREDURA_HZ) return false;
    return u.passos > 0 && (float)u.saltos / u.passos <= SIRENE_MAX_SALTOS;
  }

  bool detectarAlarme() const {
    Trecho t[16];
    int janela = quadros(2500);
    int n = listarTrechos(janela, ALARME_FMIN, ALARME_FMAX, 1, 1e9f, t, 16);
    int bipes = 0;
    for (int i = 0; i < n; i++) {
      if (duracao(t[i]) >= quadros(ALARME_CONTINUO_MS)) return true;
      if (duracao(t[i]) >= quadros(ALARME_BIPE_MIN_MS)) bipes++;
    }
    // Só conta como alarme quando o último bipe já terminou ou é longo o bastante.
    return bipes >= ALARME_MIN_BIPES;
  }

  bool detectarTelefone() const {
    int janela = quadros(TELEFONE_JANELA_MS);
    if (validos_ < janela) return false;
    int tonais = 0, saltos = 0;
    float fAnterior = -1;
    for (int i = janela - 1; i >= 0; i--) {
      const Quadro& q = idade(i);
      if (!naFaixa(q, TELEFONE_FMIN, TELEFONE_FMAX)) continue;
      tonais++;
      if (fAnterior > 0) {
        float d = fabsf(q.f0 - fAnterior);
        if (d >= 150.0f && d <= 800.0f) saltos++;
      }
      fAnterior = q.f0;
    }
    return tonais >= TELEFONE_FRACAO_TONAL * janela && saltos >= TELEFONE_MIN_SALTOS;
  }

  // Impulso = subida brusca de nível na faixa grave que volta ao normal em pouco tempo.
  // A faixa grave (90–1000 Hz) concentra a energia de uma batida e tem menos ruído de fundo.
  void detectarImpulso() {
    if (validos_ < 5) return;
    const Quadro& q = idade(0);
    float nivel = q.dbGrave;
    if (!impulsoAberto_) {
      float antes = (idade(2).dbGrave + idade(3).dbGrave + idade(4).dbGrave) / 3.0f;
      float antesTotal = (idade(2).db + idade(3).db + idade(4).db) / 3.0f;
      // O nível total também precisa subir: uma sirene que só "passa" pela faixa grave não é batida.
      if (nivel > pisoGraveDb_ + LIMIAR_ATIVO_DB && nivel - antes >= PORTA_SUBIDA_DB &&
          q.db - antesTotal >= PORTA_SUBIDA_DB * 0.5f) {
        impulsoAberto_ = true;
        inicioImpulso_ = total_;
        numNiveis_ = 0;
        picoImpulso_ = nivel;
        graveNoPico_ = nivel >= q.db - 6.0f;
        niveis_[numNiveis_++] = nivel;
      }
      return;
    }
    if (numNiveis_ < MAX_NIVEIS) niveis_[numNiveis_++] = nivel;
    if (nivel > picoImpulso_) { picoImpulso_ = nivel; graveNoPico_ = nivel >= q.db - 6.0f; }
    long dur = total_ - inicioImpulso_;
    if (nivel < picoImpulso_ - 12.0f || nivel < pisoGraveDb_ + LIMIAR_ATIVO_DB * 0.5f) {
      impulsoAberto_ = false;
      // Batida: curta e com ataque rápido (chega perto do pico em até 1 quadro). Sílabas de fala
      // e outros sons "redondos" sobem devagar e são descartados.
      // Ataque: quadros até chegar a 3 dB do pico. A energia no pico deve estar na faixa grave
      // (descarta o liga/desliga de tons agudos, como o bipe do alarme).
      int ataque = 0;
      while (ataque < numNiveis_ && niveis_[ataque] < picoImpulso_ - 3.0f) ataque++;
      bool ataqueRapido = ataque <= 1;
      if (dur <= quadros(PORTA_MAX_MS) && ataqueRapido && graveNoPico_) registrarImpulso(inicioImpulso_);
      else if (dur > quadros(PORTA_MAX_MS)) numImpulsos_ = 0;
    } else if (dur > quadros(PORTA_MAX_MS)) {
      impulsoAberto_ = false;  // durou demais: som longo, não é batida
      numImpulsos_ = 0;
    }
  }

  void registrarImpulso(long quando) {
    if (numImpulsos_ > 0) {
      long intervalo = (quando - impulsos_[numImpulsos_ - 1]) * MS_POR_QUADRO;
      if (intervalo < PORTA_INTERVALO_MIN_MS) return;          // eco da mesma batida
      if (intervalo > PORTA_INTERVALO_MAX_MS) numImpulsos_ = 0; // sequência nova
    }
    if (numImpulsos_ == MAX_IMPULSOS) {
      memmove(impulsos_, impulsos_ + 1, sizeof(long) * (MAX_IMPULSOS - 1));
      numImpulsos_--;
    }
    impulsos_[numImpulsos_++] = quando;
  }

  bool detectarPorta() const { return numImpulsos_ >= PORTA_MIN_BATIDAS; }
};
