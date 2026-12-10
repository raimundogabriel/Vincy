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
 *   Porta     rotina       3 toques curtos e leves ("toc toc toc")   ~0,75 s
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
static const PassoVibracao P_ALARME[]   = {{100, 100, 150}, {0, 0, 100}, {100, 100, 150}, {0, 0, 100},
                                           {100, 100, 150}, {0, 0, 500}};
static const PassoVibracao P_TELEFONE[] = {{80, 80, 300}, {0, 0, 150}, {80, 80, 300}, {0, 0, 600}};
static const PassoVibracao P_PORTA[]    = {{70, 70, 80}, {0, 0, 170}};

#define VIB_N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

// Mesma ordem do enum Evento (buzina, sirene, alarme, telefone, porta).
static const PadraoVibracao PADROES[NUM_EVENTOS] = {
    {P_BUZINA, VIB_N(P_BUZINA), 3},
    {P_SIRENE, VIB_N(P_SIRENE), 2},
    {P_ALARME, VIB_N(P_ALARME), 2},
    {P_TELEFONE, VIB_N(P_TELEFONE), 2},
    {P_PORTA, VIB_N(P_PORTA), 3},
};

// Toca um padrão sem travar o programa: chame atualizar() com frequência.
class ReprodutorVibracao {
 public:
  void iniciar(int evento, unsigned long agoraMs) {
    padrao_ = &PADROES[evento];
    passo_ = 0;
    repeticao_ = 0;
    inicioPasso_ = agoraMs;
  }
  void parar() { padrao_ = nullptr; }
  bool ativo() const { return padrao_ != nullptr; }

  // Retorna a intensidade (0–100%) para o instante atual.
  float atualizar(unsigned long agoraMs) {
    if (!padrao_) return 0;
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
  // intensidade: 0–100%. Acima de zero, vai de MOTOR_DUTY_MIN a MOTOR_DUTY_MAX (o motor parte e não passa de ~3 V).
  void definir(float intensidade) {
    const uint32_t MAXIMO = (1u << MOTOR_PWM_BITS) - 1;
    uint32_t duty = 0;
    if (intensidade > 0.5f) {
      float d = MOTOR_DUTY_MIN + (MOTOR_DUTY_MAX - MOTOR_DUTY_MIN) * intensidade / 100.0f;
      duty = (uint32_t)(d * MAXIMO);
    }
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PINO_MOTOR, duty);
#else
    ledcWrite(CANAL, duty);
#endif
  }
  const char* nome() const { return "transistor BC337 (PWM no GPIO7)"; }
 private:
  static const int CANAL = 0;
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
