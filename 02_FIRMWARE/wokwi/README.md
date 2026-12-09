# Projeto auxiliar (Wokwi) — gerador dos 5 sons de teste

Projeto **auxiliar** ao principal: um gerador que toca os cinco sons que a pulseira Vincy deve reconhecer
(buzina, sirene, alarme, telefone e batida na porta). Serve como fonte sonora controlada para os testes
de reconhecimento, alcance e ruído do projeto principal.

## Como abrir no Wokwi
1. Acesse https://wokwi.com/projects/482939807608968193 
3. Clique em ▶ (Start) e ative o som do navegador.

## Ligações
| Peça | Função | Pino (ESP32-S3-DevKitC-1) |
|---|---|---|
| Botão Buzina | toca a buzina | GPIO4 |
| Botão Sirene | toca a sirene | GPIO5 |
| Botão Alarme | toca o alarme | GPIO6 |
| Botão Telefone | toca o telefone | GPIO7 |
| Botão Porta | toca a batida na porta | GPIO15 |
| Potenciômetro "Volume" | regula a intensidade do som, em tempo real | GPIO1 (ADC1_CH0) |
| Alto-falante 0,5 W / 8 Ω (no Wokwi: buzzer) | saída do som (PWM, via transistor) | GPIO2 → driver (ver abaixo) |

Botões ligados ao GND, com `INPUT_PULLUP`. Apertar outro botão durante um som troca para o novo som.
O monitor serial mostra qual som está tocando e o volume.

## Alto-falante real: mini alto-falante 0,5 W / 8 Ω

O Wokwi não tem alto-falante de 8 Ω, por isso a simulação usa um buzzer no GPIO2. **Na montagem real, o
alto-falante não pode ser ligado direto no GPIO**: com 3,3 V em 8 Ω a corrente seria de ≈ 400 mA, muito acima
do limite de um pino da ESP32-S3 (≈ 40 mA).

### Driver proposto (validar em bancada)
```
 5V ──┬──────────────┐
      │              │
   C1 ═ 100 µF    ┌──┴──┐      D1 (1N4148) em antiparalelo com o alto-falante,
      │           │ AF  │◄──── catodo no +5V
 GND ─┘           │8 Ω  │
                  └──┬──┘
                     │
                    R2  10 Ω / 1 W
                     │
                     C  (coletor)
 GPIO2 ── R1 330 Ω ── B   Q1  BC337 (NPN)   (alternativa: 2N2222)
                     E  (emissor)
                     │
                    GND (comum com a ESP32)
```

| Item | Valor proposto | Por quê |
|---|---|---|
| Q1 | BC337 (ou 2N2222) | transistor NPN que suporta a corrente de pico (≈ 250 mA) |
| R1 | 330 Ω | corrente de base ≈ 7,5 mA, dentro do limite do GPIO, saturando o transistor |
| R2 | 10 Ω, **1 W** | limita a corrente: 5 V / (8 Ω + 10 Ω) ≈ 0,25 A de pico |
| D1 | 1N4148 | protege o transistor do pico de tensão da bobina do alto-falante |
| C1 | 100 µF | segura a alimentação de 5 V nos picos de corrente (evita reset) |
| Alimentação | pino 5V da placa (USB) | o alto-falante precisa de mais do que o 3V3 oferece |

**Potência no alto-falante:** com 50% de duty (volume máximo do código), ≈ 0,25² × 8 Ω × 0,5 ≈ **0,25 W**, abaixo
dos 0,5 W nominais. Sem o R2, seriam ≈ 1,3 W, e o alto-falante queimaria. No R2 ficam ≈ 0,3 W, por isso ele deve ser de 1 W.

O potenciômetro reduz o duty de 50% até 0%, então ele só diminui a potência a partir desse máximo.

## Passo a passo: montar o gerador na vida real

> Para o aluno: siga as etapas na ordem. **Monte tudo com o cabo USB desconectado.**

### 1. Separe o material
| Qtd | Componente | Observação |
|---|---|---|
| 1 | Placa ESP32-S3-DevKitC-1 (ou outra ESP32-S3) | se usar outra placa, veja a etapa 4 |
| 1 | Cabo USB de **dados** | cabo só de carga não funciona |
| 1 | Protoboard + jumpers macho-macho | |
| 5 | Botões push button (táteis) | |
| 1 | Potenciômetro 10 kΩ linear | qualquer valor entre 5 kΩ e 50 kΩ serve |
| 1 | Mini alto-falante 0,5 W / 8 Ω | |
| 1 | Transistor BC337 (ou 2N2222) | |
| 1 | Resistor 330 Ω | R1 (base do transistor) |
| 1 | Resistor 10 Ω **1 W** | R2 (limita a corrente do alto-falante) |
| 1 | Diodo 1N4148 | D1 |
| 1 | Capacitor eletrolítico 100 µF (10 V ou mais) | C1 |

### 2. Prepare o computador
1. Instale o **Arduino IDE 2** (https://www.arduino.cc/en/software).
2. Em **Arquivo → Preferências → URLs adicionais de gerenciadores de placas**, cole:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Em **Ferramentas → Placa → Gerenciador de placas**, procure **esp32** e instale **"esp32 by Espressif Systems"**.
4. Crie uma pasta chamada `sketch` e coloque o `sketch.ino` dentro dela. Abra esse arquivo no Arduino IDE.

### 3. Monte o circuito (cabo USB desconectado)
Ligue as trilhas de alimentação da protoboard: **GND** da placa na trilha azul (−) e **5V** da placa na trilha vermelha (+).

**a) Botões.** Coloque cada botão atravessando o vão central da protoboard. Em cada um, ligue uma perna ao GPIO
indicado e a perna do lado oposto ao GND. Não precisa de resistor: o código liga o pull-up interno.

| Botão | GPIO |
|---|---|
| Buzina | 4 |
| Sirene | 5 |
| Alarme | 6 |
| Telefone | 7 |
| Porta | 15 |

**b) Potenciômetro.** Uma perna da ponta no **3V3**, a outra perna da ponta no **GND** e a perna do meio no **GPIO1**.
⚠️ Use o **3V3**, nunca o 5V: a entrada analógica da ESP32 aceita no máximo 3,3 V.

**c) Alto-falante com o driver** (siga o desenho da seção "Driver proposto" acima):
1. Transistor: veja no datasheet qual perna é C (coletor), B (base) e E (emissor).
   ⚠️ No **BC337** (face plana para você, pernas para baixo) a ordem é **C-B-E**. No **2N2222 em encapsulamento
   plástico (PN2222)** costuma ser **E-B-C**, ao contrário. Confira o datasheet do seu componente.
2. **E** (emissor) → GND.
3. **B** (base) → resistor de 330 Ω → GPIO2.
4. **C** (coletor) → resistor de 10 Ω / 1 W → um fio do alto-falante.
5. O outro fio do alto-falante → 5V.
6. Diodo 1N4148 em paralelo com o alto-falante: a **faixa (catodo) do lado do 5V**.
7. Capacitor de 100 µF entre 5V e GND: a perna **mais longa (+) no 5V**, e a faixa (−) no GND.

### 4. Confira antes de ligar
- [ ] Nenhum fio liga 5V direto no GND (curto-circuito).
- [ ] O alto-falante **não** está ligado direto em nenhum GPIO.
- [ ] O potenciômetro está no 3V3, não no 5V.
- [ ] Diodo e capacitor estão na polaridade certa.
- [ ] Se a sua placa **não** for a DevKitC-1, confirme que os GPIOs 1, 2, 4, 5, 6, 7 e 15 existem e estão livres
  (em placas com display, alguns pinos já são usados). Se precisar trocar, altere as constantes `PINO_VOLUME`,
  `PINO_FALANTE` e `PINOS_BOTOES` no início do `sketch.ino`.

### 5. Grave o programa
1. Conecte o cabo USB. Na DevKitC-1, use a porta marcada **UART** (ou **COM**).
2. Em **Ferramentas → Placa**, escolha **ESP32S3 Dev Module**. Em **Ferramentas → Porta**, escolha a porta que apareceu.
3. Clique em **Carregar** (seta →).
4. Se aparecer erro de conexão: segure o botão **BOOT** da placa, aperte e solte **RST** e depois solte o **BOOT**.
   Em seguida, clique em Carregar de novo.

### 6. Teste
1. Abra **Ferramentas → Monitor Serial** em **115200** baud. Deve aparecer:
   `Vincy - gerador de sons de teste. Aperte um botao; o potenciometro regula o volume.`
2. Gire o potenciômetro até o meio e aperte cada botão. O alto-falante toca o som e o monitor mostra
   `[gerador] tocando <som>, volume <N>%`.
3. Gire o potenciômetro durante um som: o volume muda na hora.

### 7. Se algo não funcionar
| Sintoma | O que verificar |
|---|---|
| A porta não aparece no Arduino IDE | Troque o cabo (pode ser só de carga) ou a porta USB do computador |
| Monitor serial vazio | Baud em 115200; aperte RST. Se usou a porta **USB** (não a UART), ative **Ferramentas → USB CDC On Boot → Enabled** e grave de novo |
| A placa reinicia quando o som toca | Confira o capacitor de 100 µF e a ligação do GND |
| Mensagem aparece, mas não sai som | Ordem das pernas do transistor (C-B-E), resistor de 330 Ω na base, 5V no alto-falante |
| Som muito baixo | Potenciômetro no máximo? O máximo deste circuito é ≈ 0,25 W, de propósito |
| Botão não responde | O botão precisa atravessar o vão central; ligue pernas de lados opostos |
| Resistor de 10 Ω muito quente | É normal ele esquentar um pouco. Se estiver quente demais, confira se ele é de 1 W |

## Os sons (aproximações sintetizadas)
| Som | Como é gerado | Duração aprox. |
|---|---|---|
| Buzina | dois toques contínuos em 420 Hz | 2 × 1,65 s |
| Sirene | varredura 650 → 1500 → 650 Hz | 3 × 2,4 s |
| Alarme | 3 bipes de 3100 Hz e pausa | 2 × 4 s |
| Telefone | trinado 1300/1600 Hz e pausa | 3 × 1,4 s |
| Batida na porta | 3 batidas curtas e graves (180 → 120 Hz) | 2 × 1,35 s |

As frequências e durações estão em tabelas no início do `sketch.ino` e podem ser ajustadas.

## Limitações
- São sons de **onda quadrada**, não gravações reais. Para testes de bancada mais fiéis, o ideal é tocar gravações dos sons reais.
- O volume é controlado pelo **duty cycle** do PWM (0 a 50%). No Wokwi, a diferença de volume pode ser pequena. No hardware real, o volume máximo fica em ≈ 0,25 W. `TODO: medir em bancada se isso basta para os testes de alcance a 5 e 10 m.`
- Os pinos foram escolhidos para a placa DevKitC-1 do Wokwi.
