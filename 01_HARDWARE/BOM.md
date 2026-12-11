# Lista de Materiais (BOM)

> Plataforma alvo: **ESP32-S3** (Waveshare ESP32-S3-Touch-LCD-1.47).
> Revisão de hardware **v1.1 (2026-12-10)**: atualizada a partir de `reports/Pulseira Vincy com bateria.md`
> para a pulseira funcionar com segurança na bateria. Nada foi medido no hardware real ainda:
> os itens marcados **[medir]** precisam ser conferidos na bancada antes do uso.
> Preços: só há uma referência de mercado (bateria); os demais ficam como `TODO`.

## Pulseira — componentes que vão no pulso

| # | Item | Especificação | Qtd | Por que / observação | Prioridade |
|---|---|---|---|---|---|
| 1 | Placa principal | Waveshare ESP32-S3-Touch-LCD-1.47 (ESP32-S3R8, 16 MB flash, 8 MB PSRAM, LCD 1,47" JD9853, carregador Li-Po ETA6098, LDO 3,3 V ME6217) | 1 | Já disponível (placa do Enzo) | — |
| 2 | Bateria | **Li-Po 1S 3,7 V, ~500 mAh, formato 503035 (≈35 × 30 × 5 mm, ~10 g), COM circuito de proteção (PCM com corte em ~3,0 V)**, com datasheet | 1 | Autonomia estimada de ~8–9 h com Wi-Fi da casa. 250 mAh é pequena demais para o carregador da placa e para um turno. Evitar PCM genérico (DW01) que só corta em 2,4 V. Ex. no Brasil: 503035 500 mAh ≈ R$ 40 (Magazine Luiza, sem proteção confirmada) | **P0** |
| 3 | Conector da bateria | Macho compatível com o conector de bateria da placa (provavelmente MX1.25 de 2 vias **[medir]**) | 1 | **Conferir a polaridade com multímetro** antes de ligar: cabos de 2 vias existem com as duas polaridades e a inversão destrói a placa e a bateria | **P0** |
| 4 | Chave liga/desliga | Chave deslizante mini SPDT, ex. SS12D00G4 (0,5 A) | 1 | Em série com o fio + da bateria. A placa não tem chave: sem ela a bateria esvazia guardada (0,1 a 2 mA mesmo "desligada") | **P0** |
| 5 | Resistor do carregador (R18, ISET) | SMD no mesmo encapsulamento do R18 da placa (provavelmente 0402 **[medir]**), **680 kΩ** | 1 | O esquemático traz 82 kΩ ≈ **2 A de carga**, 4× o máximo de uma bateria de 500 mAh. Medir o R18 (ou a corrente de carga) antes de ligar a bateria; trocar para ficar em 150–300 mA. O valor 680 kΩ é extrapolado: conferir medindo a corrente | **P0** |
| 6 | Microfone | Módulo INMP441 (I2S, 3,3 V; **2,2 mA típ. / 2,5 mA máx. a 3,3 V**) | 1 | Mantido. Alternativa futura de menor consumo: ICS-43434 (0,49 mA), verificar disponibilidade (fim de vida em alguns fornecedores) | — |
| 7 | Motor de vibração | Moeda ERM "1027" (10 × 2,7 mm), 3 V nominal, máx. 3,6 V, ~60–90 mA girando, ~110–150 mA na partida (ref. Precision Microdrives 310-103) | 1 | O firmware agora compensa a tensão da bateria (vibra igual de 4,2 V até ~3,4 V) | — |
| 8 | Transistor do motor | BC337-25 ou BC337-40 (TO-92) | 1 | Chaveia o motor no VBAT por PWM 20 kHz | — |
| 9 | Resistor de base | 470 Ω, 1/4 W | 1 | GPIO7 → base (~5 mA de base: satura com folga) | — |
| 10 | Resistor base–GND | 10 kΩ, 1/4 W | 1 | Mantém o motor desligado no boot e no deep sleep | — |
| 11 | Diodo de roda livre | **1N5819** (Schottky 1 A) | 1 | Em antiparalelo com o motor (catodo no +). Substitui o 1N4148: a partida chega a 150 mA | P1 |
| 12 | Capacitor de reserva do motor | **100 µF / 10 V** eletrolítico ou tântalo (ou 47 µF X5R 10 V cerâmico 1206) | 1 | No ponto onde o motor pega o VBAT, ao lado do motor. Segura a partida do motor sem derrubar o 3,3 V. Substitui o 10 µF | P1 |
| 13 | Capacitor de ruído do motor | 100 nF cerâmico | 1 | Soldado nos terminais do motor | P1 |
| 14 | Fios e isolação | Fio de silicone 26–28 AWG, termorretrátil, fita Kapton | — | Retorno (GND) do motor por um fio próprio até o GND da placa, separado do GND do microfone | P1 |
| 15 | Estrutura | Impressão 3D articulada em **PETG** (corpo) + TPU (pulseira) | 1 | Com bolso próprio para a bateria, sem pressionar a célula, com respiro. PLA amolece perto de 55–60 °C (carro, sol) | P1 |

### Opcionais (só se o teste de bancada pedir)

| # | Item | Especificação | Qtd | Quando usar |
|---|---|---|---|---|
| O1 | Segundo divisor da bateria | 200 kΩ + 100 kΩ (1 %) + 100 nF, do VBAT para o **GPIO2** (ADC1) | 1 conj. | Se a leitura da bateria no GPIO12 (ADC2) continuar falhando com o Wi-Fi ligado. Depois mudar `PINO_BATERIA` para 2 em `config.h` |
| O2 | Microfone alimentado por GPIO | Nenhum componente: VDD do INMP441 no **GPIO8** (pino 20) em vez do 3V3 | — | Para cortar os ~0,8 mA do microfone em espera quando a pulseira desliga por bateria baixa. Mudar `PINO_MIC_VDD` para 8 |
| O3 | Driver háptico | Módulo DRV2605L (I2C 0x5A) | 1 | Se o BC337 não der vibrações distinguíveis. `DRIVER_MOTOR DRIVER_DRV2605L` |

### Itens que NÃO entram (já estão na placa)

Carregador (ETA6098), regulador 3,3 V (ME6217C33), seletor USB/bateria (AO3401 + MBR230), divisor da bateria
no GPIO12 (200 k/100 k). Atenção: a placa **não tem** proteção da bateria, desligamento por subtensão, sensor de
temperatura (NTC) nem chave. A proteção vem da própria bateria (item 2), da chave (item 4) e do firmware
(desliga abaixo de 3,35 V).

## Bancada — ferramentas de teste (não vão na pulseira)

| Item | Uso |
|---|---|
| Multímetro | Polaridade da bateria, R18, tensão para calibrar a leitura (`c3.92` no monitor serial), consumo em regime |
| Medidor de corrente com registro: módulo INA226 (ou INA219) + shunt de 0,1 Ω, lido por outro microcontrolador; ou Nordic PPK2 | Consumo médio real e picos no fio da bateria (o multímetro em série pode causar reset nos picos de 300+ mA) |
| Osciloscópio (se disponível) | Queda do 3,3 V nos picos de Wi-Fi + motor |
| Superfície não inflamável / saco antichamas para Li-Po | Carga supervisionada (nunca carregar no pulso) |

## Protótipo de bancada (histórico — não faz parte da versão alvo)

| Item | Especificação | Qtd | Observação |
|---|---|---|---|
| Arduino Nano | Microcontrolador do protótipo validado | 1 | Substituído pelo ESP32. Mantido aqui para rastrear os resultados de bancada. |
