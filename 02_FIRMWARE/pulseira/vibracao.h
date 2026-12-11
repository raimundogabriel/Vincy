/*
 * Vincy — pulseira — PADRÕES VIBRATÓRIOS E DRIVER DO MOTOR
 *
 * Cada som tem um padrão com RITMO diferente (o tato distingue ritmo melhor do que
 * intensidade). Urgência mais alta = padrão mais longo e mais forte.
 *
 *   Som       Urgência     Padrão (ideia)                          Duração
 *   Buzina    emergência   3 vibrações longas e fortes ("fóóó fóóó") ~2,4 s
 *   Sirene    emergência   onda: sobe e desce de intensidade, 2x     ~2,0 s
 *   Alarme    alerta       3 toques rápidos + pausa, 2x              ~2,3 s
 *   Telefone  atenção      "trim-trim" (2 médios) + pausa, 2x        ~2,7 s
 *   Porta     rotina       3 toques curtos e leves ("toc toc toc")   ~0,9 s
 *   (bateria) aviso        2 vibrações longas e fracas, 1x           ~1,0 s
 *
 * Regras físicas do motor de moeda (ERM): ~40 ms para começar a girar, ~90 ms até a força
 * total e ~115 ms para parar. Por isso: pulsos de pelo menos 150 ms e pausas de pelo menos 120 ms.
 *
 * PROPOSTA — validar com usuários surdos (teste de usabilidade, VALIDACAO_BANCADA.md item 6).
 * Os padrões são tabelas e poderão ser enviados pelo app no futuro.
 */
#pragma once
#include <stdint.h>
#include "config.h"
#include "classificador.h"

// Um passo do padrão: a intensidade (0–100%) vai de 'inicio' até 'fim' em 'ms' (rampa linear).
struct PassoVibracao {
  uint8_t inicio, fim;
  uint16_t ms;
};

struct PadraoVibracao {
  const PassoVibracao* passos;
  uint8_t numPassos;
  uint8_t repeticoes;
};

static const PassoVibracao P_BUZINA[]   = {{100, 100, 600}, {0, 0, 200}};
static const PassoVibracao P_SIRENE[]   = {{30, 100, 500}, {100, 30, 500}};
static const PassoVibracao P_ALARME[]   = {{100, 100, 150}, {0, 0, 120}, {100, 100, 150}, {0, 0, 120},
                                           {100, 100, 150}, {0, 0, 500}};
static const PassoVibracao P_TELEFONE[] = {{80, 80, 300}, {0, 0, 150}, {80, 80, 300}, {0, 0, 600}};
static const PassoVibracao P_PORTA[]    = {{60, 60, 150}, {0, 0, 150}};
static const PassoVibracao P_BATERIA[]  = {{20, 20, 400}, {0, 0, 200}, {20, 20, 400}};

#define VIB_N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

// Mesma ordem do enum Evento (buzina, sirene, alarme, telefone, porta).
static const PadraoVibracao PADROES[NUM_EVENTOS] = {
    {P_BUZINA, VIB_N(P_BUZINA), 3},
    {P_SIRENE, VIB_N(P_SIRENE), 2},
    {P_ALARME, VIB_N(P_ALARME), 2},
    {P_TELEFONE, VIB_N(P_TELEFONE), 2},
    {P_PORTA, VIB_N(P_PORTA), 3},
};
static const PadraoVibracao PADRAO_BATERIA = {P_BATERIA, VIB_N(P_BATERIA), 1};

// Toca um padrão sem travar o programa: chame atualizar() com frequência.
class ReprodutorVibracao {
 public:
  // atrasoMs: começa a vibrar só depois deste tempo (ex.: deixar o Wi-Fi transmitir antes).
  void iniciar(int evento, unsigned long agoraMs, unsigned long atrasoMs = 0) {
    iniciarPadrao(&PADROES[evento], agoraMs, atrasoMs);
  }
  void iniciarPadrao(const PadraoVibracao* padrao, unsigned long agoraMs, unsigned long atrasoMs = 0) {
    padrao_ = padrao;
    passo_ = 0;
    repeticao_ = 0;
    inicioPasso_ = agoraMs + atrasoMs;
  }
  void parar() { padrao_ = nullptr; }
  bool ativo() const { return padrao_ != nullptr; }

  // Retorna a intensidade (0–100%) para o instante atual.
  float atualizar(unsigned long agoraMs) {
    if (!padrao_) return 0;
    if ((long)(agoraMs - inicioPasso_) < 0) return 0;   // ainda no atraso inicial
    for (;;) {
      const PassoVibracao& p = padrao_->passos[passo_];
      unsigned long dec = agoraMs - inicioPasso_;
      if (dec < p.ms) return p.inicio + ((float)p.fim - p.inicio) * dec / p.ms;
      inicioPasso_ += p.ms;
      if (++passo_ >= padrao_->numPassos) {
        passo_ = 0;
        if (++repeticao_ >= padrao_->repeticoes) { padrao_ = nullptr; return 0; }
      }
    }
  }

 private:
  const PadraoVibracao* padrao_ = nullptr;
  uint8_t passo_ = 0, repeticao_ = 0;
  unsigned long inicioPasso_ = 0;
};

#ifdef ARDUINO
#include <Arduino.h>

#if DRIVER_MOTOR == DRIVER_TRANSISTOR
// ---------------------------------------------------------------------
// Transistor BC337 + diodo: o GPIO controla o motor por PWM (LEDC).
// ---------------------------------------------------------------------
class Motor {
 public:
  bool iniciar() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PINO_MOTOR, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
#else
    ledcSetup(CANAL, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
    ledcAttachPin(PINO_MOTOR, CANAL);
#endif
    definir(0);
    return true;
  }
  // Tensão da bateria (V), para compensar o duty. Chamar a cada leitura da bateria.
  void definirBateria(float vbat) {
    if (vbat > 2.5f) vbat_ = vbat;
  }

  // intensidade: 0–100%. O motor recebe de MOTOR_TENSAO_MIN_V a MOTOR_TENSAO_MAX_V (média),
  // qualquer que seja a carga da bateria. Cada pulso começa com um "chute" curto de MOTOR_CHUTE_V.
  void definir(float intensidade) {
    unsigned long agora = millis();
    float tensao = 0;
    if (intensidade > 0.5f) {
      if (!ligado_) {
        ligado_ = true;
        chuteAte_ = agora + MOTOR_CHUTE_MS;
      }
      tensao = MOTOR_TENSAO_MIN_V + (MOTOR_TENSAO_MAX_V - MOTOR_TENSAO_MIN_V) * intensidade / 100.0f;
      if ((long)(chuteAte_ - agora) > 0) tensao = MOTOR_CHUTE_V;
    } else {
      ligado_ = false;
    }
    escreverTensao(tensao);
  }
  const char* nome() const { return "transistor BC337 (PWM no GPIO7)"; }
 private:
  static const int CANAL = 0;
  float vbat_ = MOTOR_VBAT_PADRAO_V;
  bool ligado_ = false;
  unsigned long chuteAte_ = 0;

  void escreverTensao(float tensao) {
    const uint32_t MAXIMO = (1u << MOTOR_PWM_BITS) - 1;
    float d = tensao / (vbat_ - MOTOR_QUEDA_TRANSISTOR_V);   // tensão média = duty x (VBAT - queda)
    if (d > 1.0f) d = 1.0f;                                  // bateria baixa: 100% (o máximo possível)
    uint32_t duty = tensao > 0 ? (uint32_t)(d * MAXIMO) : 0;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PINO_MOTOR, duty);
#else
    ledcWrite(CANAL, duty);
#endif
  }
};

#else
// ---------------------------------------------------------------------
// DRV2605L em modo RTP (tempo real): o valor escrito no registrador 0x02 é a intensidade.
// Endereço I2C 0x5A (o touch AXS5106L usa outro endereço no mesmo barramento).
// ---------------------------------------------------------------------
#include <Wire.h>
class Motor {
 public:
  bool iniciar() {
    Wire.begin(PINO_I2C_SDA, PINO_I2C_SCL, 400000);
    uint8_t status = ler(0x00);
    uint8_t id = status >> 5;               // 3 = DRV2605, 7 = DRV2605L
    if (id != 3 && id != 7) return false;
    escrever(0x01, 0x00);                   // MODE: sai do standby
    escrever(0x1A, ler(0x1A) & 0x7F);       // FEEDBACK_CONTROL: motor ERM (excêntrico)
    escrever(0x1D, ler(0x1D) | 0x20);       // CONTROL3: ERM em malha aberta
    // OD_CLAMP: tensão máxima no motor, ~22 mV por passo em malha aberta (confirmar no datasheet).
    escrever(0x17, (uint8_t)(DRV_TENSAO_MAX_V / 0.02196f));
    escrever(0x01, 0x05);                   // MODE: RTP (tempo real)
    escrever(0x02, 0);
    return true;
  }
  void definir(float intensidade) {
    escrever(0x02, (uint8_t)(intensidade * 127.0f / 100.0f));   // RTP com sinal: 0..127
  }
  // O DRV2605L já regula a tensão no motor (OD_CLAMP), independente da bateria.
  void definirBateria(float) {}
  const char* nome() const { return "DRV2605L (I2C 0x5A, GPIO41/42)"; }
 private:
  static const uint8_t ENDERECO = 0x5A;
  void escrever(uint8_t reg, uint8_t valor) {
    Wire.beginTransmission(ENDERECO);
    Wire.write(reg);
    Wire.write(valor);
    Wire.endTransmission();
  }
  uint8_t ler(uint8_t reg) {
    Wire.beginTransmission(ENDERECO);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(ENDERECO, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
  }
};
#endif
#endif  // ARDUINO
