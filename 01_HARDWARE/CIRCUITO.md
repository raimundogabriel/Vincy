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
 │ Alimentação (v1.1): Li-Po 500 mAh│──┘  (alimenta ESP32, sensor e driver/motor)
 │ com proteção → chave → placa     │
 │ (carregador ETA6098 + LDO 3,3 V) │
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
| Motor — controle (opção A) | GPIO7 (pino 22) → 470 Ω → base BC337 | 10 kΩ base→GND, diodo 1N5819 em antiparalelo, PWM 20 kHz |
| Motor — alimentação (opção A) | VBAT (pino 2), com 100 µF ao lado do motor | duty calculado pela tensão da bateria (motor sempre com ~2,3–3,0 V médios) |
| Microfone — VDD (opcional) | GPIO8 (pino 20) em vez do 3V3 | só com `PINO_MIC_VDD 8`: o firmware corta o microfone ao desligar |
| Botão de tela | BOOT da placa (GPIO0) | acende a tela de estado por 10 s |
| Motor — opção B: DRV2605L | SDA GPIO42 (pino 12), SCL GPIO41 (pino 10), VIN 3V3 | I2C compartilhado com o touch (endereço 0x5A) |
| Tensão da bateria | GPIO12 (divisor 200 k/100 k da placa) | ADC2: com Wi-Fi a leitura pode voltar corrompida; o firmware filtra. Se não bastar: 2º divisor no GPIO2 (ADC1) |

Pinos usados pela placa (não usar): LCD GPIO21, 38, 39, 40, 45, 46; touch GPIO41, 42, 47, 48 (o I2C pode ser
compartilhado); SD GPIO13–18; USB GPIO19, 20; BOOT GPIO0; PSRAM octal GPIO33–37. Livres: GPIO1–11 (evitar GPIO3, strapping).

## Alimentação e autonomia (revisão v1.1, 2026-12-10)

> Base: `reports/Pulseira Vincy com bateria.md` (datasheets, esquemático da placa e medições publicadas).
> **Nenhum número abaixo foi medido no nosso hardware**: são estimativas a confirmar no plano de testes.

### Caminho da energia na placa (fato, esquemático Waveshare)

- USB-C → diodo MBR230 → VCC5V. Bateria → P-MOSFET AO3401 → VCC5V (o MOSFET desliga quando há USB).
- VCC5V → LDO ME6217C33 → 3,3 V (ESP32-S3, PSRAM, flash, LCD, microfone).
- Carregador chaveado ETA6098 do USB para a bateria, corrente definida pelo **R18 (82 kΩ no esquemático ≈ 2 A)**.
- Divisor 200 k/100 k da bateria no GPIO12 (ADC2). LED de carga no STAT (não vai a GPIO).
- **Não existem**: proteção da bateria, desligamento por subtensão, NTC, chave liga/desliga.
- Carregar enquanto usa funciona: com USB, o sistema roda do USB e o carregador só alimenta a bateria.

### Ligação da bateria, da chave e do motor (v1.1)

```
 Li-Po 1S ~500 mAh COM proteção
   (+) ──── chave SS12D00 ──┬── BAT+ (conector de bateria da placa)
                            └── [ponto de medição de corrente: INA226/PPK2 aqui]
   (−) ─────────────────────── BAT− (conector de bateria da placa)

 VBAT (P1 pino 2) ──┬──────────────┬──────────────┐
                    │              │              │
                  100 µF        motor (+)     1N5819 (catodo no VBAT)
                    │           motor (−) ───────┴─── coletor BC337
 GND (P1 pino 3) ───┴─────────────────────────────── emissor BC337   (fio de GND só do motor)
 GPIO7 (P1 pino 22) ── 470 Ω ──┬── base BC337
                               └── 10 kΩ ── GND
 100 nF soldado nos terminais do motor.
```

Com a chave desligada, a bateria fica isolada da placa e do motor (armazenamento seguro).

### Orçamento de consumo (estimado)

| Consumidor | Wi-Fi da casa (tela apagada entre alertas, v1.1) | Rede própria da pulseira (AP) |
|---|---|---|
| ESP32-S3 a 80 MHz ouvindo + rádio | ~40 mA (34–45) | ~120 mA (100–130) |
| Microfone INMP441 | ~2,3 mA | ~2,3 mA |
| LCD (controlador dormindo + luz apagada) | ~0,03 mA | ~0,03 mA |
| Touch (sem uso), divisor, LDO | ~0,3 mA | ~0,3 mA |
| Alertas (10 por hora: motor + tela 8 s) | ~1,2 mA | ~1,2 mA |
| **Total** | **~44 mA** | **~125–130 mA** |
| Picos | ~0,3 A (Wi-Fi a 11 dBm) + ~0,15 A (partida do motor), por milissegundos | idem |

Autonomia ≈ 80 % da capacidade ÷ consumo médio:

| Bateria | Wi-Fi da casa | Rede própria (AP) |
|---|---|---|
| 250 mAh | ~4,5 h | ~1,5 h |
| **500 mAh (recomendada)** | **~9 h** | ~3 h |
| 1000 mAh | ~18 h | ~6 h |

Consequência: a rede própria (AP) é para configuração e demonstração. No dia a dia a pulseira deve ficar na rede
de casa ou da escola. Desde a v1.1 o firmware sai do AP depois de 3 min sem app e volta a tentar a rede de casa.

### Limites de tensão (estimados)

- Com picos de Wi-Fi, o 3,3 V cai abaixo dos 3,0 V mínimos do ESP32-S3 quando a bateria fica abaixo de
  ~3,4–3,6 V (dropout do LDO + resistência interna da bateria). O brownout do chip só age em ~2,44 V, ou seja,
  ele roda fora da especificação sem reiniciar. Por isso o firmware reduz a potência do Wi-Fi (11 dBm; 8,5 dBm com
  bateria fraca) e desliga a pulseira em 3,35 V.
- Faixas do firmware (`config.h`, seção 8): normal ≥ 3,60 V; fraca < 3,60 V (aviso); crítica < 3,50 V (aviso com
  vibração própria); desliga < 3,35 V (deep sleep; só religa acima de 3,50 V).

### Carregador: o que fazer antes de ligar a primeira bateria

1. Medir o R18 com a placa desligada (ou medir a corrente no fio da bateria carregando, com a bateria entre 3,6 e 3,9 V).
2. Se for 82 kΩ (≈ 2 A) ou 360 kΩ (≈ 0,5 A, valor relatado em placas irmãs): trocar para ficar entre 150 e 300 mA
   com a bateria de 500 mAh (sugestão inicial 680 kΩ, valor extrapolado: conferir medindo).
3. Regras da turma: nunca carregar no pulso; carregar sobre superfície não inflamável, entre 10 e 30 °C, com alguém
   olhando; descartar bateria estufada; a superfície da pulseira não deve passar de ~43 °C em contato com a pele.

## Diagrama esquemático

`TODO: desenhar o esquema de ligação (KiCad, Fritzing ou equivalente) e inserir a imagem aqui.`

O esquemático deve conter, no mínimo:
- [ ] ESP32 com os pinos usados identificados.
- [ ] Sensor de som: alimentação, GND e saída (com divisor resistivo, se necessário).
- [ ] Driver do motor: transistor/MOSFET, resistor de base/gate, diodo de roda livre em antiparalelo com o motor.
- [ ] Bateria (com proteção), chave liga/desliga em série com o BAT+, R18 do carregador corrigido.
- [ ] Capacitores de desacoplamento próximos ao ESP32 e ao motor (o ruído do motor pode afetar a leitura do microfone).
- [ ] Indicação dos pontos de medição de corrente para os testes de consumo (entre a chave e o BAT+).
- [ ] 100 µF + 1N5819 no motor, com GND do motor em fio próprio.
