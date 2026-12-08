# Vincy — Pulseira Inteligente com Alertas Táteis

Sistema assistivo sonoro-tátil composto por uma pulseira inteligente (hardware + firmware) e um aplicativo móvel, que converte sons específicos do cotidiano em padrões vibratórios diferenciados para pessoas surdas ou com deficiência auditiva.

## Escopo deste repositório
Circuito eletrônico, firmware embarcado e protocolo de comunicação entre pulseira e aplicativo. A interface do app móvel em si está fora do escopo inicial.

## Como navegar
- `00_MASTER/` — visão, estado atual, personas e decisões de engenharia. **Comece por `ESTADO_ATUAL.md`.**
- `01_HARDWARE/` — circuito, lista de materiais e validação de bancada.
- `02_FIRMWARE/` — aquisição de áudio, classificação sonora e padrões vibratórios.
- `03_APP_PROTOCOLO/` — protocolo de comunicação e requisitos de UX do app.
- `04_AUDITORIA/` — riscos técnicos e plano de testes.
- `05_DOC_ORIGINAL/` — documento original do projeto.
- `logs/` — registro de handoffs entre agentes.

## Fluxo multiagente
As personas estão definidas em `00_MASTER/SKILLS.md`. Cada agente deve ler `ESTADO_ATUAL.md` antes de agir e registrar sua entrega em `logs/HANDOFFS.md`.
