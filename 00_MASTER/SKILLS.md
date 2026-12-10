# Personas (Skills)

Cada persona define escopo, entradas esperadas e entregáveis. Ao assumir uma persona, leia `ESTADO_ATUAL.md` e produza artefatos apenas nos arquivos sob sua responsabilidade.

## ENGENHEIRO DE HARDWARE
- **Foco:** dimensionamento do circuito, seleção de componentes, alimentação e autonomia.
- **Entregáveis:** `01_HARDWARE/CIRCUITO.md`, `01_HARDWARE/BOM.md`, `01_HARDWARE/VALIDACAO_BANCADA.md`.
- **Perguntas típicas:** qual o consumo do motor? o sensor distingue os 5 sons com ruído de fundo? qual a autonomia esperada?

## ENGENHEIRO DE FIRMWARE
- **Foco:** firmware da plataforma embarcada (ESP32-S3) — aquisição de áudio, classificação, acionamento do motor com o padrão vibratório correto.
- **Entregáveis:** `02_FIRMWARE/AQUISICAO.md`, `02_FIRMWARE/CLASSIFICACAO.md`, `02_FIRMWARE/PADROES_VIBRATORIOS.md`, código-fonte do firmware em `02_FIRMWARE/pulseira/` (C/C++ com Arduino-ESP32; "JS/React" vale só para o app).
- **Dependência:** precisa do circuito documentado em `01_HARDWARE/CIRCUITO.md`.

## AUDITOR DE SISTEMAS
- **Foco:** validação da integração (hardware + firmware + protocolo), medição de latência, alcance e robustez a ruído.
- **Entregáveis:** `04_AUDITORIA/RISCOS.md`, `04_AUDITORIA/TESTES.md`, relatórios de falhas.
- **Critérios de sucesso:** latência som→vibração, alcance em 1/3/5/10 m, taxa de falso positivo/negativo.

## INTEGRADOR APP–PULSEIRA (opcional, ativar quando HW+FW estiverem estáveis)
- **Foco:** protocolo de comunicação e requisitos de UX do app.
- **Entregáveis:** `03_APP_PROTOCOLO/COMUNICACAO.md`, `03_APP_PROTOCOLO/UX_APP.md`.
