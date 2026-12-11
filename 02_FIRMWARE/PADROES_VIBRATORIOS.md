# Padrões Vibratórios

## Princípio
Cada evento sonoro é mapeado a um padrão tátil distinguível **pelo ritmo**. O usuário poderá personalizar o mapeamento pelo app.

## Mapeamento padrão (proposta — implementado em `02_FIRMWARE/pulseira/vibracao.h`)
| Evento | Nível de urgência | Padrão | Duração |
|---|---|---|---|
| Batida na porta | rotina | 3 × (150 ms a 60%, pausa 150 ms) | 0,9 s |
| (bateria crítica) | aviso | 2 × 400 ms fraco, pausa 200 ms | 1,0 s |
| Telefone | atenção | 2 × (2 × 300 ms a 80% com pausa 150 ms, pausa 600 ms) | 2,7 s |
| Alarme | alerta | 2 × (3 × 150 ms a 100% com pausa 120 ms, pausa 500 ms) | 2,4 s |
| Sirene | emergência | 2 × onda (30→100→30% em 1 s) | 2,0 s |
| Buzina | emergência | 3 × (600 ms a 100%, pausa 200 ms) | 2,4 s |

## Requisitos
- Padrões devem ser distinguíveis apenas pelo tato. `TODO:` validar com usuários surdos.
- Suportar configuração remota via app (os padrões já são tabelas).

> 2026-12-10 (v1.1): pulsos de no mínimo 150 ms e pausas de no mínimo 120 ms (o motor de moeda leva ~40 ms para partir e ~90 ms para a força total); intensidade agora é tensão no motor (2,3–3,0 V), compensada pela carga da bateria, com "chute" de 40 ms a 3,5 V no início de cada pulso. Ver `reports/Pulseira Vincy com bateria.md`.
