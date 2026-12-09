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
