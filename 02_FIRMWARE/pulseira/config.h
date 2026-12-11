/*
 * Vincy — pulseira (projeto principal) — CONFIGURAÇÃO
 *
 * Tudo o que costuma mudar entre a simulação, a bancada e a pulseira fica aqui:
 * pinos, modo de simulação, driver do motor e limiares do classificador.
 *
 * Placa alvo: Waveshare ESP32-S3-Touch-LCD-1.47 (ESP32-S3R8, LCD JD9853, touch AXS5106L).
 * Pinos ocupados pela própria placa (NÃO usar): ver README.md, seção "Pinagem".
 * Pinos livres no conector de 22 pinos: IO1 a IO11 (+ SCL/SDA do I2C do touch).
 */
#pragma once

// =====================================================================
// 1. Modo de operação
// =====================================================================
// 0 = hardware real (microfone INMP441 via I2S).
// 1 = simulação (Wokwi ou bancada sem microfone): o áudio é sintetizado pelo
//     próprio firmware quando se aperta um botão; o potenciômetro soma ruído.
#ifndef MODO_SIMULACAO
#define MODO_SIMULACAO 0
#endif

// Driver do motor:
//   DRIVER_TRANSISTOR = transistor NPN (BC337) + diodo, controlado por PWM (padrão; é o que o Wokwi simula, com um LED).
//   DRIVER_DRV2605L   = módulo DRV2605L no barramento I2C da placa (compartilhado com o touch).
#define DRIVER_TRANSISTOR 1
#define DRIVER_DRV2605L   2
#ifndef DRIVER_MOTOR
#define DRIVER_MOTOR DRIVER_TRANSISTOR
#endif

// =====================================================================
// 2. Pinos (ESP32-S3) — todos no conector de 22 pinos da placa Waveshare
// =====================================================================
// Microfone INMP441 (I2S). L/R do microfone vai no GND (canal esquerdo).
#define PINO_MIC_SCK   4    // conector pino 17 — clock de bit (BCLK)
#define PINO_MIC_WS    5    // conector pino 19 — word select (LRCLK)
#define PINO_MIC_SD    6    // conector pino 21 — dados do microfone
// Opcional: alimentar o microfone por um GPIO (VDD do INMP441 no GPIO8, pino 20) em vez do 3V3.
// Com isso o firmware corta o microfone quando desliga por bateria baixa (sem isso ele
// continua gastando ~0,8 mA em espera). -1 = microfone no 3V3 (padrão).
#ifndef PINO_MIC_VDD
#define PINO_MIC_VDD   -1
#endif

// Motor com transistor: base do BC337 via resistor.
#define PINO_MOTOR     7    // conector pino 22

// DRV2605L: usa o I2C do touch (resistores de pull-up de 10 kΩ já estão na placa).
#define PINO_I2C_SDA   42   // conector pino 12 (SDA)
#define PINO_I2C_SCL   41   // conector pino 10 (SCL)

// Tensão da bateria: divisor 200 k / 100 k da própria placa (VBAT/3) no GPIO12.
// O GPIO12 é ADC2: com o Wi-Fi ligado a leitura às vezes volta corrompida (valor absurdo).
// O firmware descarta leituras fora de 2,5–4,5 V e usa a mediana (bateria.h).
// Se mesmo assim a leitura falhar, monte um segundo divisor 200 k / 100 k do VBAT para o
// GPIO2 (ADC1, sem conflito com o Wi-Fi; ver 01_HARDWARE/CIRCUITO.md) e troque para 2.
#define PINO_BATERIA   12
#define LER_BATERIA    1

// Botão BOOT da placa (GPIO0): acende a tela de estado por alguns segundos.
#define PINO_BOTAO_TELA 0

// Somente no modo de simulação (Wokwi):
#define PINO_SIM_RUIDO 1                          // potenciômetro de ruído (ADC1_CH0)
static const int PINOS_SIM_BOTOES[5] = {2, 8, 9, 10, 11};  // buzina, sirene, alarme, telefone, porta

// =====================================================================
// 3. Aquisição de áudio
// =====================================================================
#define TAXA_AMOSTRAGEM   16000   // Hz. Nyquist = 8 kHz, cobre o alarme (~3 kHz) com folga.
#define TAMANHO_FFT       512     // 32 ms de áudio por análise (resolução de 31,25 Hz)
#define PASSO_QUADRO      256     // 16 ms entre análises (sobreposição de 50%)
#define MS_POR_QUADRO     ((PASSO_QUADRO * 1000) / TAXA_AMOSTRAGEM)

// O INMP441 entrega 24 bits; o firmware converte para a escala de 16 bits (±32768).
// Ganho digital extra, se o som estiver fraco (não muda a relação sinal/ruído):
#define GANHO_DIGITAL     1.0f

// =====================================================================
// 4. Classificador (limiares iniciais — CALIBRAR em bancada)
// =====================================================================
#define FAIXA_MIN_HZ          90.0f    // faixa analisada do espectro
#define FAIXA_MAX_HZ          5000.0f
#define LIMIAR_ATIVO_DB       10.0f    // quadro "ativo": nível pelo menos isso acima do ruído de fundo
#define LIMIAR_TONAL_DB       3.0f     // som tonal precisa estar pelo menos isso acima do ruído de fundo...
#define LIMIAR_PROEMINENCIA_DB 18.0f   // ...e ter um pico no espectro isso acima da mediana (apito, sirene...)

// Buzina: tom grave e estável
#define BUZINA_FMIN           250.0f
#define BUZINA_FMAX           650.0f
#define BUZINA_MIN_MS         320
#define BUZINA_VARIACAO_HZ    100.0f   // variação máxima da frequência durante o toque

// Sirene: tom que varre a frequência de forma contínua
#define SIRENE_FMIN           450.0f
#define SIRENE_FMAX           2200.0f
#define SIRENE_MIN_MS         800
#define SIRENE_VARREDURA_HZ   300.0f   // variação mínima da frequência dentro do trecho
#define SIRENE_MAX_SALTOS     0.10f    // fração máxima de saltos bruscos (distingue do telefone)

// Alarme: bipes agudos (~3 kHz, tipo detector de fumaça)
#define ALARME_FMIN           2400.0f
#define ALARME_FMAX           4500.0f
#define ALARME_BIPE_MIN_MS    100
#define ALARME_MIN_BIPES      2
#define ALARME_CONTINUO_MS    800      // ou um apito contínuo tão longo quanto isto

// Telefone: trinado (alternância rápida entre duas frequências)
#define TELEFONE_FMIN         900.0f
#define TELEFONE_FMAX         2200.0f
#define TELEFONE_JANELA_MS    1000
#define TELEFONE_MIN_SALTOS   6
#define TELEFONE_FRACAO_TONAL 0.45f

// Batida na porta: impulsos curtos em sequência
#define PORTA_SUBIDA_DB       12.0f    // salto de nível que marca o início de uma batida
#define PORTA_MAX_MS          130      // uma batida dura no máximo isto
#define PORTA_MIN_BATIDAS     3
#define PORTA_INTERVALO_MIN_MS 100
#define PORTA_INTERVALO_MAX_MS 800

// Depois de reconhecer um som: tempo mínimo até avisar o mesmo som de novo.
#define ESPERA_MESMO_SOM_MS   4000
// Pausar a escuta enquanto o motor vibra (evita que a vibração seja "ouvida" como batida).
#define PAUSAR_ESCUTA_COM_MOTOR 1
#define ESPERA_POS_MOTOR_MS   150

// =====================================================================
// 5. Motor
// =====================================================================
#define MOTOR_PWM_FREQ        20000    // Hz, acima da faixa audível e da faixa do microfone
#define MOTOR_PWM_BITS        10
// O motor é de 3 V e fica no VBAT (3,0 a 4,2 V). Em vez de um duty fixo, o firmware calcula o
// duty pela tensão da bateria para o motor receber sempre a mesma tensão média:
//   intensidade 0%..100%  ->  MOTOR_TENSAO_MIN_V..MOTOR_TENSAO_MAX_V no motor.
// Assim a vibração não enfraquece quando a bateria descarrega.
#define MOTOR_TENSAO_MAX_V    3.0f     // tensão nominal do motor de moeda 1027
#define MOTOR_TENSAO_MIN_V    2.3f     // tensão máxima de partida no datasheet (abaixo pode não girar)
#define MOTOR_QUEDA_TRANSISTOR_V 0.15f // queda no BC337 saturado (~100 mA)
// "Chute" de partida: o motor de moeda leva ~40 ms para começar a girar e ~90 ms para chegar
// à força total. Cada pulso começa com esta tensão por este tempo.
#define MOTOR_CHUTE_V         3.5f     // máximo absoluto do motor: 3,6 V
#define MOTOR_CHUTE_MS        40
// Começa a vibrar este tempo depois de enviar o JSON (evita somar o pico do Wi-Fi ao do motor).
#define MOTOR_ATRASO_MS       30
// Se a bateria ainda não foi lida, considera esta tensão:
#define MOTOR_VBAT_PADRAO_V   3.7f
// DRV2605L: tensão máxima no motor em malha aberta (registrador OD_CLAMP, 21,33 mV por passo).
#define DRV_TENSAO_MAX_V      3.0f

// =====================================================================
// 6. Wi-Fi + JSON (comunicação com o app)
// =====================================================================
// Nome da rede e senha ficam em segredos.h (fora do git). Copie segredos_exemplo.h para segredos.h.
// Sem rede configurada, ou se não conectar em WIFI_TEMPO_CONEXAO_MS, a pulseira cria a própria
// rede (modo AP) e o celular se conecta nela (endereço 192.168.4.1).
#ifndef USAR_WIFI
#define USAR_WIFI             (!MODO_SIMULACAO)
#endif
#define WIFI_NOME_HOST        "vincy"          // http://vincy.local (mDNS) quando estiver na rede de casa
#define WIFI_TEMPO_CONEXAO_MS 20000
#define WIFI_AP_NOME          "Vincy-pulseira"
#define WIFI_AP_SENHA         "vincy1234"      // mínimo de 8 caracteres
#define WIFI_PORTA            80
#define WIFI_MAX_CLIENTES     3                // apps conectados ao mesmo tempo (WebSocket)
#define WIFI_STATUS_MS        30000            // envia o estado (bateria, rede) a cada 30 s
// Rede própria (AP) gasta ~3x mais bateria que a rede de casa (o rádio não pode dormir).
// Com a rede de casa configurada, o AP dura no máximo isto (sem app conectado) e a pulseira tenta a rede de casa de novo.
#define WIFI_AP_TEMPO_MS      180000           // 3 min
// Rede de casa caiu e o ESP32 não reconectou sozinho neste tempo: cria a rede própria.
#define WIFI_TEMPO_QUEDA_MS   60000
// Potência de transmissão: menos potência = picos de corrente menores (340 mA a 21 dBm).
// 11 dBm alcança bem dentro de casa; se o sinal (RSSI) ficar abaixo de -75 dBm, suba para WIFI_POWER_15dBm.
#define WIFI_POTENCIA               WIFI_POWER_11dBm
#define WIFI_POTENCIA_BATERIA_FRACA WIFI_POWER_8_5dBm

// =====================================================================
// 7. LCD da placa (JD9853, 172 x 320) — mostra o som reconhecido
// =====================================================================
#ifndef USAR_LCD
#define USAR_LCD              (!MODO_SIMULACAO)
#endif
#define LCD_SCK               38
#define LCD_MOSI              39
#define LCD_CS                21
#define LCD_DC                45
#define LCD_RST               40
#define LCD_LUZ               46               // luz de fundo (PWM, ativa em nível alto)
#define LCD_LARGURA           172
#define LCD_ALTURA            320
#define LCD_DESLOC_COLUNA     34               // o painel começa na coluna 34 do controlador
#define LCD_SPI_HZ            40000000
#define LCD_INVERTER_CORES    1                // se as cores saírem trocadas (fundo branco em vez de preto), mude para 0
#define LCD_TEMPO_ALERTA_MS   8000             // quanto tempo o alerta fica na tela
#define LCD_BRILHO_ALERTA     100              // % durante o alerta
#define LCD_BRILHO_REPOUSO    10               // % da tela de estado (Wi-Fi, bateria)
// Tela apagada entre alertas (luz de fundo 0 e controlador em "sleep"): economiza ~7 a 9 mA.
// A tela de estado aparece ao ligar, ao apertar o botão BOOT e quando a bateria fica fraca.
// 0 = tela de estado sempre acesa (gasta mais).
#define LCD_DORMIR_REPOUSO    1
#define LCD_TEMPO_ESTADO_MS   10000            // quanto tempo a tela de estado fica acesa

// =====================================================================
// 8. Energia
// =====================================================================
// 80 MHz basta para a FFT (~2 a 3 ms a cada 16 ms) e gasta menos que 240 MHz. O Wi-Fi exige no mínimo 80 MHz.
#define CPU_MHZ               80

// Bateria (Li-Po de 1 célula). A placa NÃO tem proteção contra descarga profunda: o firmware desliga.
// Tensões medidas em repouso (sem motor e sem transmissão). Ver reports/ e 01_HARDWARE/CIRCUITO.md.
#define BATERIA_FRACA_V       3.60f   // aviso na tela/app; Wi-Fi com potência mínima
#define BATERIA_CRITICA_V     3.50f   // aviso com vibração própria; alerta na tela mais curto
#define BATERIA_DESLIGAR_V    3.35f   // desliga (deep sleep) para proteger a bateria
// 1 = desliga com bateria baixa (USO NORMAL). 0 = só para bancada SEM bateria, ligada só no USB: sem bateria
// o pino VBAT fica com a saída do carregador, que pode dar leituras baixas e fazer a placa "desligar" no USB.
#ifndef BATERIA_PROTECAO
#define BATERIA_PROTECAO      1
#endif
#define BATERIA_RELIGAR_V     3.50f   // só volta a funcionar acima disto (histerese: evita liga-desliga)
#define BATERIA_LEITURAS_DESLIGAR 3   // leituras seguidas abaixo do limite antes de desligar
#define BATERIA_INTERVALO_MS  10000   // intervalo entre leituras
#define BATERIA_CHECAR_DORMINDO_S 300 // desligada, acorda a cada 5 min para ver se foi carregada
// Fator do divisor (200 k + 100 k) / 100 k. Calibração fina pelo monitor serial: "c3.92" (tensão do multímetro).
#define BATERIA_DIVISOR       3.0f
