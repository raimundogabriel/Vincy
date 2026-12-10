# Classificação Sonora

> Implementado em `02_FIRMWARE/pulseira/classificador.h`. Regras, resultados e limitações: `02_FIRMWARE/pulseira/README.md`, seção 1.

## Abordagem inicial
Regras sobre características por quadro de 16 ms (nível, piso de ruído adaptativo, frequência fundamental, proeminência do pico espectral, nível na faixa grave) com ~4 s de histórico.

## Eventos-alvo (v1)
| Evento | Regra resumida |
|---|---|
| Buzina | tom 250–650 Hz estável por ≥ 320 ms |
| Sirene | tom 450–2200 Hz com varredura contínua ≥ 300 Hz por ≥ 800 ms |
| Alarme | ≥ 2 bipes de 2,4–4,5 kHz ou apito contínuo ≥ 800 ms |
| Telefone | trinado 0,9–2,2 kHz (≥ 6 saltos de frequência em 1 s) |
| Batida na porta | ≥ 3 impulsos graves curtos espaçados de 100 a 800 ms |

## Métricas
- Teste no PC com os sons do gerador (`02_FIRMWARE/pulseira/teste_pc/`): 101/120 acertos, 0 confusões, 0 disparos falsos nos casos negativos; falhas só com SNR ≤ 5 dB. Latência 0,3–1,1 s.
- `TODO:` medir com sons reais em bancada (alcance, ruído, falso positivo/negativo).

## Evolução
- Com gravações dos sons reais, avaliar um modelo treinado (ex.: Edge Impulse/TFLite) no lugar das regras.
- Processamento segue embarcado (cabe com folga no ESP32-S3).
