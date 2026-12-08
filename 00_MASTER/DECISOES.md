# Registro de Decisões de Engenharia (ADR simplificado)

Formato: data · decisão · contexto · alternativas consideradas · consequências.

## 2026-12-08 · Plataforma embarcada: ESP32 ou Raspberry Pi Zero (substitui Arduino Nano)
- **Contexto:** o documento original descreve o protótipo com Arduino Nano; por decisão do autor, o projeto passa a usar ESP32 ou Raspberry Pi Zero.
- **Alternativas:** Arduino Nano (descartado).
- **Consequências:** circuito, BOM e firmware devem ser documentados para a nova plataforma; os resultados de bancada obtidos com o Nano precisam ser revalidados. `TODO: escolher entre ESP32 e Raspberry Pi Zero (e o modelo exato).`
- **Status:** aceita (escolha final da placa em aberto).

## TODO · Protocolo de comunicação pulseira↔app
- **Status:** em aberto.
