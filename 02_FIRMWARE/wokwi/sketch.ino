/*
 * Vincy — projeto auxiliar no Wokwi: GERADOR DOS 5 SONS
 * Plataforma: ESP32-S3 (Arduino-ESP32, C++)
 *
 * Serve de fonte sonora para testar o projeto principal (a pulseira).
 *   - Cada botão toca um som: buzina, sirene, alarme, telefone, batida na porta.
 *   - O potenciômetro regula a intensidade (volume) do som, em tempo real.
 *   - Saída: mini alto-falante 0,5 W / 8 Ω, acionado por PWM (LEDC) através de
 *     um transistor (no Wokwi aparece como buzzer, que não tem peça de 8 Ω).
 *     NUNCA ligar o alto-falante direto no GPIO: 3,3 V / 8 Ω ≈ 400 mA, muito
 *     acima do que um pino da ESP32-S3 fornece. Circuito no README.md.
 *   - Apertar outro botão durante um som troca para o novo som.
 *
 * PROVISÓRIO — VALIDAR
 *   - Os sons são aproximações sintetizadas (onda quadrada), não gravações.
 *   - Volume = duty cycle do PWM (0 a 50%). Com o driver do README, 50% de
 *     duty dá ≈ 0,25 W no alto-falante (abaixo dos 0,5 W nominais).
 *   - Pinos escolhidos para a ESP32-S3-DevKitC-1 do Wokwi.
 */

// ---------------- Pinos ----------------
const int PINO_VOLUME  = 1;                    // potenciômetro (ADC1_CH0)
const int PINO_FALANTE = 2;                    // base do transistor do alto-falante (PWM)
const int PINOS_BOTOES[5] = {4, 5, 6, 7, 15};  // buzina, sirene, alarme, telefone, porta

// ---------------- PWM ----------------
const int PWM_RESOLUCAO = 10;                  // duty de 0 a 1023
const int DUTY_MAXIMO   = 512;                 // 50% = volume máximo. Não aumentar: acima disso
                                               // a potência no alto-falante passa do previsto.
const int PWM_CANAL     = 0;                   // usado só no core 2.x

const unsigned long DEBOUNCE_MS = 40;
const unsigned long PASSO_VARREDURA_MS = 5;    // atualização da frequência nas varreduras

// ---------------- Definição dos sons ----------------
// Um trecho toca de freqInicio até freqFim (Hz) em duracaoMs. Frequência 0 = silêncio.
// Se freqInicio != freqFim, a frequência varia linearmente (varredura).
struct Trecho {
  uint16_t freqInicio;
  uint16_t freqFim;
  uint16_t duracaoMs;
};

struct Som {
  const char* nome;
  const Trecho* trechos;
  uint8_t numTrechos;
  uint8_t repeticoes;
};

// Buzina: dois toques graves e contínuos.
const Trecho T_BUZINA[] = {{420, 420, 400}, {0, 0, 150}, {420, 420, 700}, {0, 0, 400}};
// Sirene: sobe e desce (tipo "wail").
const Trecho T_SIRENE[] = {{650, 1500, 1200}, {1500, 650, 1200}};
// Alarme (tipo detector de fumaça): 3 bipes agudos e uma pausa.
const Trecho T_ALARME[] = {{3100, 3100, 500}, {0, 0, 500}, {3100, 3100, 500}, {0, 0, 500},
                           {3100, 3100, 500}, {0, 0, 1500}};
// Telefone: trinado alternando duas frequências, depois pausa.
const Trecho T_TELEFONE[] = {{1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                             {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                             {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                             {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                             {1300, 1300, 40}, {1600, 1600, 40}, {1300, 1300, 40}, {1600, 1600, 40},
                             {0, 0, 600}};
// Batida na porta: três batidas curtas e graves.
const Trecho T_PORTA[] = {{180, 120, 50}, {0, 0, 200}, {180, 120, 50}, {0, 0, 200},
                          {180, 120, 50}, {0, 0, 800}};

#define N(a) (sizeof(a) / sizeof((a)[0]))

const Som SONS[5] = {
  {"buzina",          T_BUZINA,   N(T_BUZINA),   2},
  {"sirene",          T_SIRENE,   N(T_SIRENE),   3},
  {"alarme",          T_ALARME,   N(T_ALARME),   2},
  {"telefone",        T_TELEFONE, N(T_TELEFONE), 3},
  {"batida_na_porta", T_PORTA,    N(T_PORTA),    2},
};

// ---------------- Saída PWM (compatível com core 2.x e 3.x) ----------------
void pwmIniciar() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PINO_FALANTE, 1000, PWM_RESOLUCAO);
#else
  ledcSetup(PWM_CANAL, 1000, PWM_RESOLUCAO);
  ledcAttachPin(PINO_FALANTE, PWM_CANAL);
#endif
}

void pwmSaida(uint32_t freq, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (freq > 0) ledcChangeFrequency(PINO_FALANTE, freq, PWM_RESOLUCAO);
  ledcWrite(PINO_FALANTE, freq > 0 ? duty : 0);
#else
  if (freq > 0) ledcChangeFrequency(PWM_CANAL, freq, PWM_RESOLUCAO);
  ledcWrite(PWM_CANAL, freq > 0 ? duty : 0);
#endif
}

// ---------------- Volume ----------------
uint32_t lerDuty() {
  return (uint32_t)analogRead(PINO_VOLUME) * DUTY_MAXIMO / 4095;
}

int dutyParaPercentual(uint32_t duty) { return (int)(duty * 100 / DUTY_MAXIMO); }

// ---------------- Reprodutor (não bloqueante) ----------------
struct Reprodutor {
  int som = -1;              // -1 = parado
  uint8_t trecho = 0;
  uint8_t repeticao = 0;
  unsigned long inicioTrecho = 0;
  unsigned long ultimaAtualizacao = 0;
  uint32_t freqAtual = 0;
  uint32_t dutyAtual = 0;
} rep;

void aplicarSaida(uint32_t freq, uint32_t duty, bool forcar) {
  if (forcar || freq != rep.freqAtual || duty != rep.dutyAtual) {
    pwmSaida(freq, duty);
    rep.freqAtual = freq;
    rep.dutyAtual = duty;
  }
}

void tocar(int idx) {
  rep.som = idx;
  rep.trecho = 0;
  rep.repeticao = 0;
  rep.inicioTrecho = millis();
  rep.ultimaAtualizacao = 0;
  uint32_t duty = lerDuty();
  Serial.printf("[gerador] tocando %s, volume %d%%\n", SONS[idx].nome, dutyParaPercentual(duty));
  aplicarSaida(SONS[idx].trechos[0].freqInicio, duty, true);
}

void parar() {
  aplicarSaida(0, 0, true);
  Serial.printf("[gerador] fim de %s\n", SONS[rep.som].nome);
  rep.som = -1;
}

void atualizarSom() {
  if (rep.som < 0) return;
  const Som& s = SONS[rep.som];
  unsigned long agora = millis();
  unsigned long decorrido = agora - rep.inicioTrecho;

  // Avança para o próximo trecho quando o atual termina.
  while (decorrido >= s.trechos[rep.trecho].duracaoMs) {
    rep.inicioTrecho += s.trechos[rep.trecho].duracaoMs;
    decorrido = agora - rep.inicioTrecho;
    rep.trecho++;
    if (rep.trecho >= s.numTrechos) {
      rep.trecho = 0;
      rep.repeticao++;
      if (rep.repeticao >= s.repeticoes) {
        parar();
        return;
      }
    }
  }

  if (agora - rep.ultimaAtualizacao < PASSO_VARREDURA_MS) return;
  rep.ultimaAtualizacao = agora;

  const Trecho& t = s.trechos[rep.trecho];
  uint32_t freq = t.freqInicio;
  if (t.freqFim != t.freqInicio && t.duracaoMs > 0) {
    long delta = (long)t.freqFim - (long)t.freqInicio;
    freq = (uint32_t)((long)t.freqInicio + delta * (long)decorrido / (long)t.duracaoMs);
  }
  aplicarSaida(freq, lerDuty(), false);   // volume segue o potenciômetro em tempo real
}

// ---------------- Botões ----------------
bool estadoEstavel[5];
bool leituraAnterior[5];
unsigned long ultimaMudanca[5];

void lerBotoes() {
  unsigned long agora = millis();
  for (int i = 0; i < 5; i++) {
    bool leitura = digitalRead(PINOS_BOTOES[i]);
    if (leitura != leituraAnterior[i]) {
      leituraAnterior[i] = leitura;
      ultimaMudanca[i] = agora;
    }
    if (agora - ultimaMudanca[i] >= DEBOUNCE_MS && leitura != estadoEstavel[i]) {
      estadoEstavel[i] = leitura;
      if (leitura == LOW) tocar(i);   // INPUT_PULLUP: pressionado = LOW
    }
  }
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pwmIniciar();
  pwmSaida(0, 0);
  for (int i = 0; i < 5; i++) {
    pinMode(PINOS_BOTOES[i], INPUT_PULLUP);
    estadoEstavel[i] = leituraAnterior[i] = HIGH;
    ultimaMudanca[i] = 0;
  }
  Serial.println("Vincy - gerador de sons de teste. Aperte um botao; o potenciometro regula o volume.");
}

void loop() {
  lerBotoes();
  atualizarSom();
}
