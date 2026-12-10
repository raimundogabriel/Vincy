# Lista de Materiais (BOM)

> Plataforma alvo: **ESP32** (decisão do autor em 2026-12-08). Itens sem informação no repositório ou no PDF ficam como `TODO`.

## Pulseira (versão alvo — ESP32)

| Item | Especificação | Qtd | Custo estimado | Link/Fornecedor | Status |
|---|---|---|---|---|---|
| Plataforma embarcada | Waveshare ESP32-S3-Touch-LCD-1.47 (ESP32-S3R8, 16 MB flash, 8 MB PSRAM, carregador Li-Po integrado) | 1 | `TODO` | `TODO` | definida |
| Sensor de som | Microfone INMP441 (I2S, 3,3 V, ~1,4 mA) | 1 | `TODO` | `TODO` | proposta (ver `02_FIRMWARE/pulseira/README.md`) |
| Motor de vibração | Tipo moeda ERM 1027 (10 × 2,7 mm, 3 V, ~60–90 mA) — confirmar datasheet | 1 | `TODO` | `TODO` | proposta |
| Driver do motor | BC337 (opção A, escolhida para começar) ou módulo DRV2605L (opção B) | 1 | `TODO` | `TODO` | proposta; comparativo no README do firmware |
| Diodo de roda livre | 1N4148 ou 1N5819 | 1 | `TODO` | `TODO` | opção A |
| Resistores de base | 470 Ω (série) + 10 kΩ (base→GND) | 2 | `TODO` | `TODO` | opção A |
| Bateria | `TODO: tipo, tensão, capacidade (mAh)` | 1 | `TODO` | `TODO` | a definir |
| Módulo de carga/proteção da bateria | Integrado na placa (ETA6098) | 0 | — | — | conferir se a bateria escolhida tem proteção própria |
| Regulador de tensão | Integrado na placa (3,3 V) | 0 | — | — | — |
| Chave liga/desliga | `TODO` | 1 | `TODO` | `TODO` | a definir |
| Capacitores | 10 µF eletrolítico (VBAT) + 100 nF cerâmico (no motor) | 2 | `TODO` | `TODO` | opção A |
| Fios/conectores | `TODO` | — | `TODO` | `TODO` | a definir |
| Estrutura | Impressão 3D articulada | 1 | `TODO` | — | definido (fonte: PDF) |

## Protótipo de bancada (histórico — não faz parte da versão alvo)

| Item | Especificação | Qtd | Observação |
|---|---|---|---|
| Arduino Nano | Microcontrolador do protótipo validado | 1 | Substituído pelo ESP32. Mantido aqui para rastrear os resultados de bancada. |
