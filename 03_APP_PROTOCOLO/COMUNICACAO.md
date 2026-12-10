# Protocolo de Comunicação Pulseira ↔ App

> Implementado em `02_FIRMWARE/pulseira/rede.h`. Detalhes e exemplos: `02_FIRMWARE/pulseira/README.md`, seção 5b.

## Requisitos
- Baixa latência para entrega de alertas.
- Baixo consumo de energia na pulseira.
- Configuração remota de sons e padrões vibratórios.

## Decisão atual (2026-12-09)
- **Wi-Fi + JSON agora; BLE depois** (decisão do autor: "primeiro fazer, depois melhorar").
- Transporte: **WebSocket** (`ws://<ip>/ws`) para empurrar os alertas na hora; `GET /status` em JSON; página de teste em `GET /`.
- Rede: a pulseira entra na rede de casa (`segredos.h`) ou cria a rede própria `Vincy-pulseira` (192.168.4.1).

## Formato de mensagens (JSON, uma por mensagem WebSocket)
Pulseira → app:
- `{"tipo":"evento","id":12,"evento":"sirene","urgencia":"emergencia","t_ms":123456}` (`"teste":true` quando disparado por teste)
- `{"tipo":"status","dispositivo":"vincy-pulseira","bateria_v":3.91,"rssi":-58,"ip":"...","ativos":{...},"t_ms":...}` (ao conectar e a cada 30 s)

App → pulseira:
- `{"cmd":"testar","evento":"sirene"}`
- `{"cmd":"ativar","evento":"porta","valor":false}` (salvo na memória da pulseira)
- `{"cmd":"status"}`

Eventos: `buzina`, `sirene`, `alarme`, `telefone`, `batida_na_porta` (o app também pode mandar `porta`).
Urgências: `emergencia`, `alerta`, `atencao`, `rotina`.

## Segurança e pareamento
- `TODO:` hoje não há autenticação; qualquer aparelho na mesma rede vê os alertas. Senha da rede própria é fixa.
- `TODO:` configuração dos padrões vibratórios pelo app (os padrões já são tabelas no firmware).
- `TODO:` migrar para BLE (menor consumo), mantendo o mesmo JSON.
