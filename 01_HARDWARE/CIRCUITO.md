# Circuito Eletrônico

> **Plataforma alvo:** ESP32-S3 — Waveshare ESP32-S3-Touch-LCD-1.47 (placa do Enzo).
> **Protótipo validado em bancada:** Arduino Nano + sensor de som + motor de vibração, em estrutura articulada impressa em 3D (fonte: `05_DOC_ORIGINAL/Resumo_do_Projeto_Vincy.pdf`).
>
> Convenção deste documento:
> - **Fato**: vem do PDF ou de decisão do autor.
> - **Proposta — validar**: sugestão de engenharia baseada em restrições gerais do ESP32; precisa de confirmação em bancada.
> - `TODO`: informação ainda inexistente no repositório.

## Visão geral (diagrama em blocos)

Fluxo operacional em 5 etapas (fato, PDF §3): captação do áudio → processamento/classificação → identificação dos eventos selecionados pelo usuário → comunicação do alerta → acionamento do padrão vibratório.

```
                 ┌──────────────────────────────────────────────┐
                 │                    ESP32                     │
 ┌───────────┐   │  ┌───────────┐   ┌──────────────┐  ┌───────┐ │   ┌────────┐   ┌───────────┐
 │  Sensor   │──▶│  │ Aquisição │──▶│ Classificação│─▶│Filtro │─┼──▶│ Driver │──▶│  Motor de │
 │  de som   │   │  │ (ADC/I2S) │   │  (5 sons)    │  │eventos│ │   │ (TODO) │   │  vibração │
 └───────────┘   │  └───────────┘   └──────────────┘  │usuário│ │   └────────┘   └───────────┘
                 │                                    └───┬───┘ │
                 │                  ┌──────────────────┐   │     │
                 │                  │ Comunicação c/ app│◀──┘     │◀──── configurações
                 │                  │ (BLE candidato,   │─────────┼────▶ (categorias, urgência,
                 │                  │  TODO)            │         │       padrões) — app móvel
                 │                  └──────────────────┘         │
                 └──────────────────────────────────────────────┘
                                       ▲
 ┌──────────────────────────────────┐  │
 │ Alimentação: bateria (TODO) →    │──┘  (alimenta ESP32, sensor e driver/motor)
 │ carregador/proteção (TODO) →     │
 │ regulação 3,3 V (TODO)           │
 └──────────────────────────────────┘
```

Observações:
- O processamento embarcado (no ESP32) **versus** distribuído (classificação no celular) ainda está em avaliação (fato, PDF §4). O diagrama assume classificação embarcada; se for distribuída, o bloco "Classificação" migra para o app e a comunicação passa a transportar áudio/características. `TODO: decisão.`
- Protótipo (Nano) × alvo (ESP32): o Nano não tem rádio; a comunicação com o app é uma capacidade nova da placa alvo. Os resultados de bancada do Nano **precisam ser revalidados** no ESP32.

## Componentes e pinagem

> Atualizado em 2026-12-09 para a placa **Waveshare ESP32-S3-Touch-LCD-1.47** (conferido no esquemático oficial).
> A pinagem anterior (GPIO34/GPIO25) era do ESP32 clássico e não existe no ESP32-S3. Detalhes, desenho do driver
> e passo a passo de montagem: `02_FIRMWARE/pulseira/README.md`.

| Componente | Pino ESP32-S3 (conector de 22 pinos) | Observações |
|---|---|---|
| Microfone INMP441 — SCK | GPIO4 (pino 17) | I2S; proposta — validar |
| Microfone INMP441 — WS | GPIO5 (pino 19) | |
| Microfone INMP441 — SD | GPIO6 (pino 21) | L/R no GND (canal esquerdo) |
| Microfone — VDD / GND | 3V3 (pino 8) / GND | |
| Motor — controle (opção A) | GPIO7 (pino 22) → 470 Ω → base BC337 | 10 kΩ base→GND, diodo 1N4148 em antiparalelo, PWM 20 kHz |
| Motor — alimentação (opção A) | VBAT (pino 2) | duty limitado a 72% para motor de 3 V |
| Motor — opção B: DRV2605L | SDA GPIO42 (pino 12), SCL GPIO41 (pino 10), VIN 3V3 | I2C compartilhado com o touch (endereço 0x5A) |
| Tensão da bateria | GPIO12 (divisor 200 k/100 k da placa) | ADC2: pode falhar com Wi-Fi ligado |

Pinos usados pela placa (não usar): LCD GPIO21, 38, 39, 40, 45, 46; touch GPIO41, 42, 47, 48 (o I2C pode ser
compartilhado); SD GPIO13–18; USB GPIO19, 20; BOOT GPIO0; PSRAM octal GPIO33–37. Livres: GPIO1–11 (evitar GPIO3, strapping).

## Alimentação e autonomia

Nenhum valor numérico está disponível no repositório ou no PDF. O PDF cita "otimizar o consumo de bateria" como próxima etapa. Grandezas a levantar:

| Grandeza | Valor | Como obter |
|---|---|---|
| Tensão de operação do ESP32 | 3,3 V (lógica da plataforma) | — |
| Tensão nominal do motor | `TODO` | Datasheet do motor |
| Corrente do motor (partida e regime) | `TODO` | Datasheet + medição com multímetro em série |
| Consumo em repouso/escuta (sem rádio) | `TODO` | Medição em bancada |
| Consumo com rádio ativo (BLE) | `TODO` | Medição em bancada |
| Consumo durante alerta (motor ligado) | `TODO` | Medição em bancada |
| Bateria (tipo, tensão, capacidade em mAh) | `TODO` | Definição do autor |
| Carregamento/proteção da bateria | `TODO` | Definição do autor |
| Autonomia alvo (horas de uso) | `TODO` | Requisito do autor |

Estimativa de autonomia (a preencher quando houver dados): `autonomia [h] ≈ capacidade [mAh] / consumo médio [mA]`, com consumo médio ponderado pelo tempo em escuta e pelo tempo em alerta.

Consideração de projeto: a escuta é contínua (o microfone e a aquisição não podem dormir enquanto monitoram sons), então o consumo em escuta tende a dominar a autonomia. `TODO: medir para confirmar.`

## Diagrama esquemático

`TODO: desenhar o esquema de ligação (KiCad, Fritzing ou equivalente) e inserir a imagem aqui.`

O esquemático deve conter, no mínimo:
- [ ] ESP32 com os pinos usados identificados.
- [ ] Sensor de som: alimentação, GND e saída (com divisor resistivo, se necessário).
- [ ] Driver do motor: transistor/MOSFET, resistor de base/gate, diodo de roda livre em antiparalelo com o motor.
- [ ] Bateria, módulo de carga/proteção, chave liga/desliga e regulação.
- [ ] Capacitores de desacoplamento próximos ao ESP32 e ao motor (o ruído do motor pode afetar a leitura do microfone).
- [ ] Indicação dos pontos de medição de corrente para os testes de consumo.
