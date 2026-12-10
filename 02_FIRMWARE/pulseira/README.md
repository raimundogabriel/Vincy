# Pulseira Vincy (projeto principal) — firmware ESP32-S3

Firmware da pulseira: ouve o ambiente com um microfone, reconhece **buzina, sirene, alarme, telefone e
batida na porta** e avisa a pessoa **surda** com um **padrão de vibração diferente para cada som**.
Cada aviso também aparece **na tela da placa** (nome do som na cor da urgência) e vai para o **app por Wi-Fi**
(JSON por WebSocket), além do monitor serial.

> O público do Vincy são pessoas **surdas ou com deficiência auditiva** (o aviso é tátil). Para pessoas
> cegas o problema seria outro (elas ouvem os sons), então este firmware não trata esse caso.

Este é o projeto **principal**. O projeto auxiliar `02_FIRMWARE/wokwi/` é o **gerador** que toca os 5 sons
para testar a pulseira. Os sons do gerador e os sons sintéticos deste firmware usam as mesmas tabelas.

| Arquivo | O que faz |
|---|---|
| `pulseira.ino` | programa principal: lê o áudio, classifica, aciona o motor, imprime o JSON |
| `config.h` | **tudo que se ajusta**: pinos, modo de simulação, driver do motor, limiares |
| `audio.h` | aquisição: microfone INMP441 (I2S) ou áudio sintético (simulação) |
| `dsp.h` | análise de cada quadro: nível, frequência fundamental, proeminência do pico (FFT de 512 pontos) |
| `classificador.h` | regras que reconhecem os 5 sons |
| `vibracao.h` | padrões vibratórios e driver do motor (transistor ou DRV2605L) |
| `tela.h` | LCD da placa: tela de repouso e tela de alerta |
| `rede.h` | Wi-Fi + JSON: WebSocket para o app, `/status` e página de teste |
| `segredos_exemplo.h` | modelo do `segredos.h` (nome e senha da rede de casa; o `segredos.h` não vai para o git) |
| `sons_sinteticos.h` | os 5 sons do gerador, sintetizados (substituem o microfone no Wokwi) |
| `wokwi/diagram.json` | circuito da simulação |
| `teste_pc/` | teste do classificador no computador, sem placa |

---

## 1. Como funciona

```
 INMP441 ──I2S──▶ blocos de 16 ms ──▶ FFT 512 pts ──▶ características ──▶ 5 detectores ──▶ padrão ──▶ driver ──▶ motor
 (microfone)      (16 kHz)            (janela 32 ms)   nível, f0,          (regras)         vibratório   BC337 ou
                                                       proeminência,                                     DRV2605L
                                                       nível grave                      └──▶ JSON no serial (futuro: app)
```

A cada 16 ms o firmware analisa os últimos 32 ms de áudio e mede:
- **nível** (dB) e o **piso de ruído** do ambiente, que se adapta sozinho;
- **frequência fundamental (f0)**, já corrigindo quando o pico mais forte é um harmônico;
- **proeminência**: quanto o pico do espectro fica acima da mediana. Um tom (apito, sirene, buzina) tem pico
  muito proeminente mesmo quando o ruído total é mais forte que ele;
- **nível grave** (90–1000 Hz), onde fica a energia de uma batida.

Com cerca de 4 s de histórico, cinco detectores procuram o "formato" de cada som:

| Som | Regra (valores iniciais, em `config.h`) | Latência medida* |
|---|---|---|
| Buzina | tom grave (250–650 Hz), estável (varia < 100 Hz) por ≥ 320 ms | 0,30 s |
| Sirene | tom de 450–2200 Hz que varre ≥ 300 Hz de forma contínua por ≥ 800 ms | 0,79 s |
| Alarme | ≥ 2 bipes agudos (2,4–4,5 kHz) ou um apito contínuo ≥ 800 ms | 1,11 s |
| Telefone | em 1 s, tom de 0,9–2,2 kHz com ≥ 6 saltos de frequência (trinado) | 0,46 s |
| Batida na porta | ≥ 3 impulsos graves, curtos (≤ 130 ms), de ataque rápido, espaçados de 100 a 800 ms | 0,58 s |

\* do início do som até o aviso, com os sons do gerador, no teste do PC.

Se dois detectores disparam juntos, vale a ordem de urgência (sirene, buzina, alarme, telefone, porta).
Depois de avisar, o mesmo som só é avisado de novo após 4 s (um alarme que continua tocando gera um aviso a cada ~4 s).
**Enquanto o motor vibra, a escuta pausa** (o microfone "ouve" a vibração do próprio motor).

Por que regras e não uma rede neural: são explicáveis, cabem com folga no ESP32-S3, dá para ajustar cada
som no `config.h`, e não exigem um banco de gravações que o projeto ainda não tem. Quando houver gravações
dos sons reais, um modelo treinado (ex.: Edge Impulse/TensorFlow Lite) pode substituir o `classificador.h`
mantendo o resto.

### Resultado do teste no PC (`teste_pc/`)
Os 5 sons do gerador, em 3 formas de onda × 2 volumes × 4 níveis de ruído (120 casos):

| | buzina | sirene | alarme | telefone | porta | nada |
|---|---|---|---|---|---|---|
| **buzina** | 21 | 0 | 0 | 0 | 0 | 3 |
| **sirene** | 0 | 20 | 0 | 0 | 0 | 4 |
| **alarme** | 0 | 0 | 21 | 0 | 0 | 3 |
| **telefone** | 0 | 0 | 0 | 21 | 0 | 3 |
| **porta** | 0 | 0 | 0 | 0 | 18 | 6 |

- **Nenhuma confusão** entre sons e **nenhum disparo falso** nos casos negativos (ruído constante, ruído
  que aumenta de repente, palmas isoladas, rajadas tipo fala, notas musicais curtas).
- As falhas são todas com **ruído mais forte ou quase tão forte quanto o som** (relação sinal-ruído ≤ 5 dB).
- Também reconhece variantes mais próximas dos sons reais: buzina de dois tons (400+500 Hz), sirene
  "yelp" rápida e batida feita de ruído grave que decai.

Isto valida a lógica, **não** o desempenho com sons reais: microfone, sala, distância e os sons de verdade
mudam tudo. A calibração em bancada (seção 7) é obrigatória.

---

## 2. Microfone: INMP441 (I2S) — e por quê

| Opção | Saída | Prós | Contras |
|---|---|---|---|
| **INMP441** (escolhido) | digital I2S, 24 bits | sem ADC: imune a ruído elétrico do motor e do Wi-Fi; resposta plana de 60 Hz a 15 kHz (cobre a batida grave e o alarme de 3 kHz); SNR 61 dB; ~1,4 mA; 3,3 V; módulo barato e fácil de achar | 3 sinais (SCK, WS, SD); o fabricante (TDK) o tirou de linha, mas os módulos seguem comuns |
| ICS-43434 / SPH0645 | digital I2S | mesmas vantagens; substitutos diretos do INMP441 | menos comuns no Brasil (o SPH0645 tem um atraso de 1 bit; exige ajuste) |
| MAX9814 | analógica, com ganho automático | um fio só (ADC) | o ADC do ESP32-S3 é ruidoso; o ganho automático distorce o nível (atrapalha detectar batidas); consome mais |
| KY-037 / KY-038 | analógica + saída de limiar | muito barato | sem amplificação decente; o sinal analógico é fraco e ruidoso: só serve para "tem barulho", **não** para distinguir 5 sons |

**Sugestão de compra: INMP441.** É o microfone I2S mais comum no Brasil e o mais usado em projetos com ESP32
(muitos exemplos e tutoriais). Quanto ao consumo, o microfone **não é o problema**: ~1,4 mA contra dezenas de mA
do ESP32 com Wi-Fi. Trocar por um ICS-43434 (~0,5 mA, mesma ligação) economiza menos de 1 mA, então só vale a
pena na versão final, se ele for fácil de comprar.

Ligação do INMP441: **VDD → 3V3**, **GND → GND**, **L/R → GND** (canal esquerdo), **SCK → GPIO4**,
**WS → GPIO5**, **SD → GPIO6**. Microfone longe do motor, com o furo voltado para fora da pulseira.

---

## 3. Motor e driver

**Sugestão de compra: motor de vibração tipo moeda "1027"** (ERM, 10 mm de diâmetro × 2,7 mm, 3 V, com fios).
É o mais comum (é o vibracall de celular), barato, fino o bastante para a pulseira e encostado na pele dá uma
vibração bem perceptível. Corrente típica de 60–90 mA (**confirmar no anúncio/datasheet e medir**).

| Motor | Comum? | Consumo | Na pulseira | Driver |
|---|---|---|---|---|
| **Moeda ERM 1027 / 1034 (3 V)** — recomendado | muito | ~60–90 mA, só durante o aviso | fino, cola com fita dupla face | BC337 ou DRV2605L |
| Cilíndrico de celular antigo (4 × 8 mm) | comum (sucata) | parecido | vibração mais fraca no pulso, difícil de fixar | BC337 ou DRV2605L |
| LRA (ressonante, ex.: 0832) | menos | mais eficiente, toque mais "seco" | bom | **só DRV2605L** (precisa de sinal alternado) |

O motor **pesa pouco na bateria**: só liga nos avisos (~2 s cada). Dez avisos por hora gastam menos de 1 mAh.
Quem define a autonomia é o ESP32 escutando o tempo todo, o Wi-Fi e a luz da tela (seção 4).

### BC337 × DRV2605L
| | **BC337 + diodo** (opção A) | **DRV2605L** (opção B) |
|---|---|---|
| Onde achar | qualquer loja de eletrônica; já está na bancada (gerador) | módulo pronto em lojas online; às vezes só importado |
| Peças | transistor, 2 resistores, diodo, 2 capacitores | 1 módulo (4 fios) |
| Pinos do ESP32 | GPIO7 (PWM) | I2C já existente (GPIO41/42), nenhum pino novo |
| Motores | só ERM | ERM e LRA |
| Qualidade do toque | boa; o motor demora ~30–50 ms para acelerar e para desacelerar | melhor: partida e frenagem ativas, pulsos curtos mais nítidos (ajuda a distinguir os padrões) |
| Consumo extra | ~5 mA na base, só enquanto vibra | pequeno; o chip fica em espera entre os avisos |
| Proteção do motor | limitada pelo duty máximo no firmware | limite de tensão no próprio chip |
| Montagem por alunos | fácil, mas tem polaridade e ordem C-B-E | mais fácil (só 4 fios) |
| Firmware | pronto (padrão) | pronto (`#define DRIVER_MOTOR DRIVER_DRV2605L`) |

**Recomendação:** começar com o **BC337** (já disponível). Se no teste com usuários os padrões curtos
(porta, alarme) ficarem "embolados", trocar pelo DRV2605L: o código já suporta os dois.

O GPIO do ESP32-S3 fornece poucos mA a 3,3 V: **nunca ligue o motor direto no pino.** Duas opções:

### Opção A (padrão): transistor BC337 + diodo
É o mesmo transistor do gerador, então já existe na bancada. O motor é alimentado pelo **VBAT** (bateria,
3,0–4,2 V); o firmware limita o duty do PWM a 72% para o motor de 3 V não passar de ~3 V médios.

```
 VBAT (pino 2) ──┬───────────┬──────────┐
                 │           │          │
          C1 ═ 10 µF    ┌────┴────┐     │
                 │      │  MOTOR  │   D1 1N4148 (ou 1N5819)
 GND ────────────┘      │  ERM 3V │     │  catodo (faixa) no VBAT
                        └────┬────┘     │
                             ├──────────┘     C2 100 nF em paralelo com o motor (reduz ruído)
                             C (coletor)
 GPIO7 ── R1 470 Ω ───────── B   Q1 BC337
             │               E (emissor)
            R2 10 kΩ         │
             │               │
 GND ────────┴───────────────┴──── GND
```

| Item | Valor | Por quê |
|---|---|---|
| Q1 | BC337 (ou 2N2222) | aguenta a corrente do motor (até ~120 mA na partida) com folga |
| R1 | 470 Ω | corrente de base ≈ 5,5 mA: satura o transistor até ~110 mA e fica dentro do limite do GPIO |
| R2 | 10 kΩ (base→GND) | mantém o motor desligado enquanto o ESP32 inicia (pino flutuando) |
| D1 | 1N4148 ou 1N5819 | absorve o pico de tensão da bobina quando o motor desliga |
| C1 | 10 µF | segura o VBAT nos picos de partida do motor |
| C2 | 100 nF cerâmico | reduz o ruído elétrico das escovas do motor |
| PWM | 20 kHz | acima da faixa audível e da faixa do microfone |

### Opção B (melhor tátil): módulo DRV2605L
Driver dedicado de motores hápticos: partida e frenagem ativas (os toques ficam mais "secos" e o ritmo fica
mais nítido), proteção do motor e nenhum componente discreto. Usa o **I2C que a placa já tem para o touch**
(SDA = GPIO42, SCL = GPIO41, pinos 12 e 10 do conector; o touch usa outro endereço). Ligue **VIN do módulo no
3V3** (não no VBAT: os resistores de pull-up do módulo iriam para 4,2 V no I2C da placa). Para usar:
`#define DRIVER_MOTOR DRIVER_DRV2605L` no `config.h`.

---

## 4. Pinagem na placa Waveshare ESP32-S3-Touch-LCD-1.47

Conferida no esquemático oficial da placa. **Pinos usados pela própria placa (não usar):** LCD (GPIO21, 38,
39, 40, 45, 46), touch (GPIO41, 42, 47, 48), cartão SD (GPIO13–18), bateria (GPIO12), USB (GPIO19, 20),
BOOT (GPIO0), memória PSRAM interna (GPIO33–37). Sobram para nós **GPIO1 a GPIO11**, todos no conector de 22 pinos.

| Conector (pino) | Sinal | Ligação na pulseira |
|---|---|---|
| 2 | VBAT | + do motor (opção A) |
| 3, 4, 6 | GND | GND do microfone, emissor do BC337, GND do DRV2605L |
| 8 | 3V3 | VDD do microfone, VIN do DRV2605L |
| 10 | SCL (GPIO41) | SCL do DRV2605L (opção B) |
| 12 | SDA (GPIO42) | SDA do DRV2605L (opção B) |
| 17 | GPIO4 | SCK do INMP441 |
| 19 | GPIO5 | WS do INMP441 |
| 21 | GPIO6 | SD do INMP441 |
| 22 | GPIO7 | R1 470 Ω → base do BC337 (opção A) |

Livres para o futuro: GPIO1, 2, 8, 9, 10, 11 (o GPIO3 é pino de *strapping* do boot: evitar).
A pinagem antiga do `01_HARDWARE/CIRCUITO.md` (GPIO34/GPIO25) era do ESP32 clássico e não existe no S3.

### Alimentação e autonomia
A placa já tem **carregador de bateria Li-Po (ETA6098)**, chaveamento USB/bateria e regulador de 3,3 V.
Uma bateria Li-Po de 1 célula (3,7 V) basta; a tensão dela é lida pelo GPIO12 (comando `b` no serial).

Estimativas para ordem de grandeza (**nada medido ainda**):

| Parte | Consumo estimado | Quando | Como o firmware economiza |
|---|---|---|---|
| ESP32-S3 processando o áudio | ~20–30 mA | sempre | CPU a 80 MHz (`CPU_MHZ`) |
| Wi-Fi conectado (modem sleep) | ~+20–40 mA em média, picos de mais de 100 mA | sempre | rádio dorme entre os sinais do roteador |
| Luz de fundo da tela | `TODO: medir` | sempre | 10% em repouso, 100% só nos 8 s do alerta |
| INMP441 | ~1,4 mA (datasheet) | sempre | — |
| Motor | ~60–90 mA | só no aviso (~2 s) | — |

Total provável: **~50–80 mA**. `autonomia (h) ≈ capacidade (mAh) ÷ consumo médio (mA)`: uma bateria de
500 mAh daria ~6–10 h; uma de 1000 mAh, ~12–20 h. O Wi-Fi é a maior parte que dá para cortar: passar
para BLE depois deve reduzir bastante. Medir com multímetro em série no VBAT antes de escolher a bateria.

---

## 5. Padrões vibratórios

O tato distingue **ritmo** melhor do que intensidade, então cada som tem um ritmo próprio. Os padrões ficam
em tabelas no `vibracao.h` (e no futuro poderão vir do app). **Proposta: validar com usuários surdos.**

| Som | Urgência | Padrão | Duração |
|---|---|---|---|
| Buzina | emergência | 3 × (600 ms forte, pausa 200 ms) | 2,4 s |
| Sirene | emergência | 2 × onda (sobe 30→100% em 500 ms, desce em 500 ms) | 2,0 s |
| Alarme | alerta | 2 × (3 toques de 150 ms com pausas de 100 ms, pausa 500 ms) | 2,3 s |
| Telefone | atenção | 2 × ("trim-trim": 2 × 300 ms a 80%, pausa 600 ms) | 2,7 s |
| Porta | rotina | 3 × (80 ms a 70%, pausa 170 ms) — "toc toc toc" | 0,75 s |

Para sentir cada padrão sem tocar o som, digite `1` a `5` no monitor serial.

---

## 5a. Tela

- **Repouso:** "VINCY", "Ouvindo...", a rede Wi-Fi, o endereço IP (para o app) e a bateria. Luz de fundo a 10%.
- **Alerta:** tela inteira na cor da urgência (vermelho = emergência, laranja = alerta, azul = atenção,
  verde = rotina), símbolo, nome do som em letras grandes e a urgência. Luz a 100% por 8 s.
- Ajustes em `config.h`: `LCD_TEMPO_ALERTA_MS`, `LCD_BRILHO_REPOUSO` (0 apaga a tela em repouso e economiza bateria),
  `LCD_INVERTER_CORES` (se as cores saírem trocadas, por exemplo fundo branco em vez de preto).
- Precisa da biblioteca **Adafruit GFX Library** (Arduino IDE → Gerenciador de Bibliotecas).
- A sequência de inicialização do controlador JD9853 veio do exemplo da Waveshare. **Ainda não testada na placa.**

## 5b. Comunicação com o app (Wi-Fi + JSON)

A pulseira vira um pequeno servidor web. Ela tenta a **rede de casa** (configure em `segredos.h`, copiando
`segredos_exemplo.h`). Se não houver rede configurada, ou se não conectar em 20 s, ela **cria a própria rede**
`Vincy-pulseira` (senha `vincy1234`) e fica em `http://192.168.4.1`. O endereço aparece na tela e no serial.

| Endereço | Para quê |
|---|---|
| `http://<ip>/` | **página de teste**: abra no navegador do celular. Mostra cada alerta ao vivo e tem botões para testar a vibração. Serve de "app provisório" para a apresentação. |
| `http://<ip>/status` | estado em JSON (bateria, sinal, sons ativos) |
| `ws://<ip>/ws` | **WebSocket**: a pulseira empurra cada alerta na hora. É o que o app em React deve usar (`new WebSocket(...)` já existe no React e no React Native). |
| `http://vincy.local/` | mesmo que o IP, na rede de casa (funciona em computadores e iPhone; em Android nem sempre) |

Mensagens da pulseira para o app:
```json
{"tipo":"evento","id":12,"evento":"sirene","urgencia":"emergencia","t_ms":123456}
{"tipo":"status","dispositivo":"vincy-pulseira","bateria_v":3.91,"rssi":-58,"ip":"192.168.0.20",
 "ativos":{"buzina":true,"sirene":true,"alarme":true,"telefone":true,"batida_na_porta":true},"t_ms":123456}
```
Comandos do app para a pulseira:
```json
{"cmd":"testar","evento":"sirene"}
{"cmd":"ativar","evento":"porta","valor":false}
{"cmd":"status"}
```
`ativar` liga/desliga o aviso de um som e **fica salvo** na pulseira (continua valendo depois de desligar).
O status é enviado ao conectar e a cada 30 s. Até 3 apps conectados ao mesmo tempo.

**Segurança (provisório):** qualquer pessoa na mesma rede pode ver os alertas e mandar comandos; a rede própria
tem senha fixa. Antes de usar fora da escola: senha por pulseira e, de preferência, migrar para BLE com pareamento.

## 6. Passo a passo: simular no Wokwi

O Wokwi **não simula microfone I2S**. No modo de simulação o próprio firmware gera os 5 sons (os mesmos do
gerador) e passa esse áudio pelo **mesmo** código de análise e classificação. O LED laranja faz o papel do motor
(o brilho segue a intensidade da vibração).

1. Entre em https://wokwi.com e crie um projeto **ESP32-S3** (Arduino).
2. Aba `diagram.json`: apague o conteúdo e cole o de `wokwi/diagram.json`.
3. Aba `sketch.ino`: cole o conteúdo de `pulseira.ino` e **descomente** a linha `// #define MODO_SIMULACAO 1`
   (tire as duas barras).
4. Crie os arquivos `config.h`, `audio.h`, `dsp.h`, `classificador.h`, `vibracao.h` e `sons_sinteticos.h`
   (botão de "+"/novo arquivo ao lado das abas) e cole o conteúdo de cada um.
5. Clique em ▶. Aperte um botão: o monitor serial mostra `[sim] tocando <som>` e, quando o som é reconhecido,
   `{"evento":"<som>",...}`. O LED pisca no padrão daquele som.
6. Gire o potenciômetro **"Ruido de fundo"** para testar o reconhecimento com ruído (no máximo, o ruído fica
   mais forte que o som e o reconhecimento começa a falhar, como esperado).

| Botão | GPIO (só na simulação) |
|---|---|
| Buzina | 2 |
| Sirene | 8 |
| Alarme | 9 |
| Telefone | 10 |
| Porta | 11 |
| Potenciômetro de ruído | 1 |
| LED "Motor" (+ resistor 220 Ω) | 7 |

Se a simulação ficar lenta, ela continua correta: o firmware não tenta "recuperar" o tempo perdido.
No modo de simulação a tela e o Wi-Fi ficam desligados (o Wokwi não tem essa placa); o resto é igual.

---

## 7. Passo a passo: montar e gravar a pulseira de verdade

> Para o aluno: siga na ordem. **Monte tudo com o cabo USB e a bateria desconectados.**

### 7.1 Material
| Qtd | Componente | Observação |
|---|---|---|
| 1 | Waveshare ESP32-S3-Touch-LCD-1.47 | a placa do projeto |
| 1 | Módulo microfone **INMP441** | I2S, 3,3 V |
| 1 | Motor de vibração tipo moeda 3 V (ERM, 10 mm) | |
| 1 | Transistor BC337 (ou 2N2222) | opção A |
| 1 | Resistor 470 Ω | R1 |
| 1 | Resistor 10 kΩ | R2 |
| 1 | Diodo 1N4148 (ou 1N5819) | D1 |
| 1 | Capacitor eletrolítico 10 µF (10 V ou mais) | C1 |
| 1 | Capacitor cerâmico 100 nF | C2 |
| — | ou: módulo **DRV2605L** no lugar de Q1, R1, R2, D1 e C2 | opção B |
| 1 | Bateria Li-Po 3,7 V (1 célula) | capacidade a definir após medir o consumo |
| 1 | Cabo USB-C de **dados** | |

### 7.2 Prepare o computador
1. Instale o **Arduino IDE 2** e o pacote **"esp32 by Espressif Systems"** (igual ao README do gerador).
2. Em **Ferramentas → Gerenciar Bibliotecas**, instale **Adafruit GFX Library** (aceite instalar as dependências).
3. Crie uma pasta `pulseira` com **todos** os arquivos `.ino` e `.h` desta pasta e abra o `pulseira.ino`.
4. Copie `segredos_exemplo.h` para `segredos.h` e escreva o nome e a senha da rede Wi-Fi (ou deixe vazio para
   usar a rede própria da pulseira).

### 7.3 Ligações
A tela e o Wi-Fi já estão na placa: não precisam de ligação.

1. **Microfone:** VDD → pino 8 (3V3); GND → pino 3 (GND); L/R → GND; SCK → pino 17 (GPIO4);
   WS → pino 19 (GPIO5); SD → pino 21 (GPIO6). Fios curtos (até ~10 cm): o I2S é sensível a fio longo.
2. **Motor, opção A** (desenho da seção 3): emissor do BC337 → GND; base → R1 470 Ω → pino 22 (GPIO7);
   R2 10 kΩ entre a base e o GND; coletor → um fio do motor; o outro fio do motor → pino 2 (VBAT);
   diodo em paralelo com o motor, **faixa no VBAT**; 100 nF em paralelo com o motor; 10 µF entre VBAT e GND
   (perna **longa** no VBAT).
   ⚠️ No BC337 (face plana para você, pernas para baixo) a ordem é **C-B-E**; confira o datasheet do seu componente.
3. **Motor, opção B:** DRV2605L VIN → 3V3; GND → GND; SDA → pino 12; SCL → pino 10; fios do motor nas saídas
   OUT+/OUT− do módulo. No `config.h`: `#define DRIVER_MOTOR DRIVER_DRV2605L`.

### 7.4 Confira antes de ligar
- [ ] O motor **não** está ligado direto em nenhum GPIO.
- [ ] Microfone no **3V3**, nunca no VBAT nem no 5 V.
- [ ] Diodo e capacitor eletrolítico na polaridade certa.
- [ ] Nada ligado nos GPIOs da placa reservados ao LCD, touch e cartão SD (seção 4).

### 7.5 Gravar
1. Conecte o USB-C. Em **Ferramentas**: Placa **ESP32S3 Dev Module**; **USB CDC On Boot: Enabled** (a placa usa
   o USB nativo; sem isso o monitor serial fica vazio); **Flash Size: 16MB**; **PSRAM: OPI PSRAM**.
2. Escolha a porta e clique em **Carregar**. Se não conectar: segure **BOOT**, conecte o cabo (ou aperte RESET),
   solte o BOOT e carregue de novo.

### 7.6 Teste
1. Monitor serial em 115200. Deve aparecer `Vincy - pulseira...`, o driver do motor e `Audio: microfone INMP441`.
2. Digite `1` a `5`: o motor vibra cada padrão e a tela mostra o alerta.
3. No celular, conecte na mesma rede da pulseira e abra o endereço que aparece na tela. Os botões da página
   também disparam a vibração, e os alertas aparecem lá na hora.
4. Digite `d`: o diagnóstico mostra 5 colunas por quadro (`db piso f0 proeminencia dbGrave`). Fale perto do
   microfone: o `db` deve subir. Se ficar parado num valor fixo ou em zero, confira as ligações do I2S.
5. Toque os sons com o **gerador** (`02_FIRMWARE/wokwi/`) a ~1 m: cada um deve gerar o JSON e a vibração.

### 7.7 Calibração (com o gerador e, depois, com sons reais)
1. Ligue o diagnóstico (`d`) e toque um som de cada vez. Abra o **Plotter Serial** para ver as curvas.
2. Anote a `f0` e a `proeminencia` de cada som. Se a f0 real sair da faixa do `config.h`
   (ex.: a campainha do seu telefone tocar em 2,5 kHz), ajuste `TELEFONE_FMIN/FMAX` e afins.
3. Se o som não é reconhecido de longe: baixe `LIMIAR_PROEMINENCIA_DB` (ex.: 15) ou aumente `GANHO_DIGITAL`.
   Se aparecem disparos falsos: suba os limiares ou as durações mínimas.
4. Repita o teste de alcance (1, 3, 5 e 10 m) e de ruído do `01_HARDWARE/VALIDACAO_BANCADA.md` e registre os resultados.

| Sintoma | O que verificar |
|---|---|
| Monitor serial vazio | **USB CDC On Boot: Enabled**; baud 115200; aperte RESET |
| `db` não muda com som | SCK/WS/SD trocados; L/R do microfone no GND; microfone no 3V3 |
| Motor não vibra no teste `1`..`5` | ordem C-B-E do transistor; R1 na base; motor no VBAT com a bateria ligada (sem bateria, veja a nota abaixo da tabela) |
| Placa reinicia quando vibra | capacitor de 10 µF; bateria fraca |
| Reconhece o som errado | rode o diagnóstico e compare a f0 com as faixas do `config.h` |
| Dispara sozinho com barulho | aumente `LIMIAR_PROEMINENCIA_DB`, `PORTA_MIN_BATIDAS` ou as durações mínimas |

Sem bateria, o pino VBAT fica só com a saída do carregador da placa, que não é uma fonte estável para o motor.
Para testar na bancada sem bateria, ligue o + do motor no 3V3 e ajuste `MOTOR_DUTY_MAX` para 0,9.

---

## 8. Teste do classificador no computador

Roda os 5 sons (com várias formas de onda, volumes e ruídos) e os casos negativos pelo mesmo código do firmware.
Precisa de um compilador C++ (g++, clang ou `zig c++`):

```
cd 02_FIRMWARE/pulseira/teste_pc
g++ -O2 -std=c++11 -I.. teste_classificador.cpp -o teste
./teste
```

Rode de novo sempre que mudar algum limiar no `config.h`, para ver se não piorou outro som.

---

## 9. Limitações e pendências

- **Sons reais ≠ sons do gerador.** As faixas de frequência foram escolhidas para cobrir os sons típicos
  (buzina 300–500 Hz, sirenes 500–1800 Hz, detector de fumaça ~3 kHz), mas cada telefone, campainha e
  sirene é diferente. Toques de celular musicais podem não ser reconhecidos como telefone.
  Sirenes de dois tons alternados (tipo europeia) podem ser confundidas com telefone. `TODO: gravar os sons reais.`
- **Voz cantada ou vogal longa grave** pode parecer buzina (tom estável de 250–650 Hz). Testar em bancada.
- **A escuta pausa durante a vibração** (~1 a 3 s). Um segundo som nesse intervalo só é avisado se continuar depois.
- **Tela e Wi-Fi ainda não testados na placa** (só compilados). A inicialização do LCD veio do exemplo da Waveshare.
- **Wi-Fi primeiro, BLE depois** (decisão do autor, 2026-12-09). O Wi-Fi é o maior consumo depois do próprio ESP32.
- Com o Wi-Fi ligado, a leitura da bateria (GPIO12, ADC2) pode falhar; o firmware mantém a última leitura válida.
- Sem autenticação nos comandos do app (ver 5b, "Segurança").
- O código compila no core Arduino-ESP32 2.0.14 (testado). Para o core 3.x há compatibilidade no código, mas
  não foi compilado; o driver I2S usado é o "legado", que no 3.x gera um aviso de obsoleto mas funciona.
- Consumo e autonomia: **nada medido ainda**.
