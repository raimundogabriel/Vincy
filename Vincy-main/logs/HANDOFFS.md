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
