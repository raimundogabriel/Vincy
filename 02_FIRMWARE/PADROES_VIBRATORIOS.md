# Padrões Vibratórios

## Princípio
Cada evento sonoro é mapeado a um padrão tátil distinguível **pelo ritmo**. O usuário poderá personalizar o mapeamento pelo app.

## Mapeamento padrão (proposta — implementado em `02_FIRMWARE/pulseira/vibracao.h`)
| Evento | Nível de urgência | Padrão | Duração |
|---|---|---|---|
| Batida na porta | rotina | 3 × (80 ms a 70%, pausa 170 ms) | 0,75 s |
| Telefone | atenção | 2 × (2 × 300 ms a 80% com pausa 150 ms, pausa 600 ms) | 2,7 s |
| Alarme | alerta | 2 × (3 × 150 ms a 100% com pausa 100 ms, pausa 500 ms) | 2,3 s |
| Sirene | emergência | 2 × onda (30→100→30% em 1 s) | 2,0 s |
| Buzina | emergência | 3 × (600 ms a 100%, pausa 200 ms) | 2,4 s |

## Requisitos
- Padrões devem ser distinguíveis apenas pelo tato. `TODO:` validar com usuários surdos.
- Suportar configuração remota via app (os padrões já são tabelas).
