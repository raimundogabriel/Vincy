# Circuito Eletrônico

> **Plataforma alvo:** ESP32 (decisão do autor em 2026-12-08; modelo exato `TODO`).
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

| Componente | Pino no Nano (protótipo) | Pino no ESP32 (proposta — validar) | Observações |
|---|---|---|---|
| Sensor de som — saída analógica | `TODO` | GPIO34 (ADC1_CH6, somente entrada) | Usar sempre ADC1 (GPIO32–39): ADC2 fica indisponível com Wi-Fi/BLE ativos. Modelo do sensor `TODO`. |
| Sensor de som — saída digital (limiar), se houver | `TODO` | GPIO35 (somente entrada) | Só se o módulo tiver saída D0 de comparador. |
| Microfone I2S (alternativa, se o sensor for digital) | — | `TODO` (BCLK / WS / DATA) | Só se o sensor escolhido for I2S; substitui as linhas acima. |
| Motor de vibração — controle | `TODO` | GPIO25 (saída, PWM via LEDC) | **Não acionar o motor direto pelo GPIO**: o ESP32 opera em 3,3 V com corrente por pino limitada. Usar transistor/MOSFET + diodo de roda livre, ou módulo driver. Driver `TODO`. |
| Alimentação do sensor | `TODO` | 3V3 / GND | Confirmar se o sensor opera em 3,3 V (`TODO`). Se for 5 V e tiver saída analógica, a saída pode exceder 3,3 V e exigir divisor resistivo. |
| Alimentação do motor | `TODO` | Trilho da bateria ou 3V3 (`TODO`) | Depende da tensão nominal do motor (`TODO`). |
| Alimentação geral | `TODO` (USB?) | Pino 3V3 ou VIN/5V da placa (`TODO`) | Depende de bateria e regulador (`TODO`). |

Pinos a evitar no ESP32 (restrições gerais da plataforma): GPIO0, 2, 12 e 15 (strapping de boot), GPIO6–11 (flash SPI) e ADC2 (conflito com rádio).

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
