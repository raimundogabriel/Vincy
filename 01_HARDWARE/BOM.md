# Lista de Materiais (BOM)

> Plataforma alvo: **ESP32** (decisão do autor em 2026-12-08). Itens sem informação no repositório ou no PDF ficam como `TODO`.

## Pulseira (versão alvo — ESP32)

| Item | Especificação | Qtd | Custo estimado | Link/Fornecedor | Status |
|---|---|---|---|---|---|
| Plataforma embarcada | ESP32 (`TODO: modelo/placa — ex.: DevKit, S3, C3, módulo compacto`) | 1 | `TODO` | `TODO` | plataforma definida; modelo em aberto |
| Sensor de som | `TODO: modelo; saída analógica, digital ou I2S; tensão de operação` | 1 | `TODO` | `TODO` | usado no protótipo; modelo a confirmar |
| Motor de vibração | `TODO: modelo, tensão nominal, corrente` | 1 | `TODO` | `TODO` | usado no protótipo; modelo a confirmar |
| Driver do motor | `TODO: transistor/MOSFET ou módulo driver` | 1 | `TODO` | `TODO` | necessário (GPIO do ESP32 não aciona motor direto) |
| Diodo de roda livre | `TODO` | 1 | `TODO` | `TODO` | necessário se o driver for transistor discreto |
| Resistor de base/gate | `TODO: valor` | 1 | `TODO` | `TODO` | necessário se o driver for transistor discreto |
| Bateria | `TODO: tipo, tensão, capacidade (mAh)` | 1 | `TODO` | `TODO` | a definir |
| Módulo de carga/proteção da bateria | `TODO` | 1 | `TODO` | `TODO` | a definir |
| Regulador de tensão | `TODO: depende da bateria e da placa ESP32` | 0–1 | `TODO` | `TODO` | a definir |
| Chave liga/desliga | `TODO` | 1 | `TODO` | `TODO` | a definir |
| Capacitores de desacoplamento | `TODO: valores` | `TODO` | `TODO` | `TODO` | a definir |
| Fios/conectores | `TODO` | — | `TODO` | `TODO` | a definir |
| Estrutura | Impressão 3D articulada | 1 | `TODO` | — | definido (fonte: PDF) |

## Protótipo de bancada (histórico — não faz parte da versão alvo)

| Item | Especificação | Qtd | Observação |
|---|---|---|---|
| Arduino Nano | Microcontrolador do protótipo validado | 1 | Substituído pelo ESP32. Mantido aqui para rastrear os resultados de bancada. |
