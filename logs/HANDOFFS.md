# Registro de Handoffs entre Agentes

Formato: data · persona de origem · persona de destino · resumo · artefatos atualizados.

## 2026-12-08 · SETUP · estrutura inicial criada
- **Origem:** agente de setup
- **Destino:** ENGENHEIRO DE HARDWARE
- **Resumo:** estrutura de diretórios e arquivos-base criada; próximo passo é detalhar o circuito.
- **Artefatos:** todos os arquivos da estrutura inicial.

## 2026-12-08 · ENGENHEIRO DE HARDWARE · circuito documentado para ESP32
- **Origem:** ENGENHEIRO DE HARDWARE
- **Destino:** ENGENHEIRO DE FIRMWARE
- **Resumo:** autor confirmou o ESP32 como plataforma (Nano = só o protótipo histórico; Pi Zero descartado). Documentados: diagrama em blocos, pinagem proposta (sensor → GPIO34/ADC1, ou I2S se o sensor for digital; motor → GPIO25/PWM via transistor + diodo de roda livre), grandezas de consumo a medir, BOM e plano de testes. Nenhuma especificação de componente foi inventada: modelos, correntes, bateria e padrões vibratórios continuam `TODO`, com perguntas ao autor em `01_HARDWARE/VALIDACAO_BANCADA.md`.
- **Atenção para o firmware:** usar apenas ADC1 (o ADC2 conflita com BLE/Wi-Fi); a pinagem é uma proposta e pode mudar quando o modelo do sensor for confirmado; os padrões vibratórios ainda não estão definidos.
- **Pendência fora do escopo:** `00_MASTER/SKILLS.md` ainda cita "ESP32 ou Raspberry Pi Zero".
- **Artefatos:** `01_HARDWARE/CIRCUITO.md`, `01_HARDWARE/BOM.md`, `01_HARDWARE/VALIDACAO_BANCADA.md`, `00_MASTER/DECISOES.md`, `00_MASTER/PROJETO.md`, `00_MASTER/ESTADO_ATUAL.md`, `logs/HANDOFFS.md`.

## 2026-12-09 · ENGENHEIRO DE FIRMWARE · projeto auxiliar no Wokwi (gerador de sons)
- **Origem:** ENGENHEIRO DE FIRMWARE
- **Destino:** autor (revisão) / AUDITOR DE SISTEMAS
- **Resumo:** por decisão do autor, o projeto Wokwi é **auxiliar** ao principal: um gerador que toca os 5 sons (buzina, sirene, alarme, telefone, batida na porta), um por botão, num alto-falante via PWM, com o volume regulado por potenciômetro. Arquivos: `02_FIRMWARE/wokwi/` (`sketch.ino`, `diagram.json`, `README.md`). Pinos: GPIO4/5/6/7/15 botões, GPIO1 potenciômetro, GPIO2 alto-falante.
- **Limitações:** sons sintetizados em onda quadrada (não são gravações); volume por duty cycle. Saída real definida pelo autor: mini alto-falante 0,5 W / 8 Ω, via transistor BC337 + 10 Ω / 1 W em série (≈ 0,25 W máx.; proposta, validar em bancada; circuito em `02_FIRMWARE/wokwi/README.md`). `TODO: medir se o volume basta para alcance de 5 e 10 m.`
- **Pendências do projeto principal (não tratadas aqui):** `SKILLS.md` cita "ESP32 ou Raspberry Pi Zero" e framework "Js, React"; `CIRCUITO.md` usa GPIO34/GPIO25 (pinos do ESP32 clássico, não da S3); Wi-Fi × BLE e autonomia.
- **Artefatos:** `02_FIRMWARE/wokwi/*`, `00_MASTER/ESTADO_ATUAL.md`, `logs/HANDOFFS.md`.

## 2026-12-09 · ENGENHEIRO DE FIRMWARE · firmware da pulseira (projeto principal)
- **Origem:** ENGENHEIRO DE FIRMWARE
- **Destino:** autor (revisão e montagem) / AUDITOR DE SISTEMAS
- **Resumo:** criado `02_FIRMWARE/pulseira/` (C/C++ Arduino-ESP32): INMP441 I2S (GPIO4/5/6) → FFT 512 a cada 16 ms → classificador de regras (buzina, sirene, alarme, telefone, porta) → padrões vibratórios por ritmo, motor por BC337 (GPIO7, VBAT) ou DRV2605L (I2C GPIO41/42). Pinagem conferida no esquemático da Waveshare ESP32-S3-Touch-LCD-1.47. Modo de simulação para Wokwi (áudio sintético dos sons do gerador, botões + potenciômetro de ruído, LED = motor). Teste no PC (`teste_pc/`): 101/120, 0 confusões, 0 falsos positivos. Compila no core 2.0.14 nas 3 variantes.
- **Não validado:** hardware real, sons reais, consumo, padrões táteis com usuários. Comunicação com o app não implementada (JSON só no serial).
- **Artefatos:** `02_FIRMWARE/pulseira/*`, `01_HARDWARE/CIRCUITO.md`, `01_HARDWARE/BOM.md`, `02_FIRMWARE/AQUISICAO.md`, `CLASSIFICACAO.md`, `PADROES_VIBRATORIOS.md`, `00_MASTER/*`.

## 2026-12-09 · ENGENHEIRO DE FIRMWARE · tela + Wi-Fi/JSON + componentes
- **Resumo:** respostas do autor: componentes ainda não comprados (sugeridos INMP441 e motor moeda 1027, BC337 primeiro); Wi-Fi + JSON agora, BLE depois; LCD deve mostrar o som. Implementados `tela.h` (JD9853 via SPI + Adafruit GFX; alerta na cor da urgência) e `rede.h` (STA ou AP próprio, WebSocket `/ws`, `/status`, página de teste em `/`, comandos `testar`/`ativar`/`status`, sons ativos salvos em NVS). CPU a 80 MHz. Compila nas 3 variantes. Não testado em hardware.
- **Artefatos:** `02_FIRMWARE/pulseira/*`, `03_APP_PROTOCOLO/COMUNICACAO.md`, `00_MASTER/*`, `01_HARDWARE/BOM.md`, `.gitignore`.

## 2026-12-10 · ENGENHEIRO DE FIRMWARE/HARDWARE · revisão v1.1 (bateria)
- **Resumo:** pesquisa de bateria em `reports/Pulseira Vincy com bateria.md` (notas em `research_notes/`). Corrigidos os 2 erros do firmware: leitura do ADC2 com Wi-Fi (novo `bateria.h`: janela 2,5–4,5 V, mediana, calibração `c<volts>`) e AP sem retorno (`rede.h`: 3 min sem app → tenta a rede de casa; queda > 1 min → AP). Adicionados: estados de bateria com avisos (tela, JSON `aviso`, vibração própria) e desligamento em deep sleep < 3,35 V com trava de religar; TX 11/8,5 dBm; motor com duty pela tensão da bateria, chute de 40 ms e atraso de 30 ms após o Wi-Fi; pulsos ≥150 ms; tela dorme entre alertas (BOOT acende o estado); motivo de reset e contagem de brownouts na NVS e no status; opção de microfone alimentado por GPIO8. Hardware: `01_HARDWARE/BOM.md` e `CIRCUITO.md` v1.1. Compila (real, sim, DRV2605L, mic no GPIO).
- **Não validado:** nada medido em hardware; valor do R18; consumo real; leitura do ADC2 com Wi-Fi na placa.
- **Artefatos:** `02_FIRMWARE/pulseira/*`, `01_HARDWARE/BOM.md`, `01_HARDWARE/CIRCUITO.md`, `02_FIRMWARE/PADROES_VIBRATORIOS.md`, `03_APP_PROTOCOLO/COMUNICACAO.md`, `00_MASTER/*`.
