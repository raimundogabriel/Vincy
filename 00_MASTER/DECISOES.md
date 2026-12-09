# Registro de Decisões de Engenharia (ADR simplificado)

Formato: data · decisão · contexto · alternativas consideradas · consequências.

## 2026-12-08 · Plataforma embarcada: ESP32 (substitui Arduino Nano)
- **Contexto:** o documento original descreve o protótipo com Arduino Nano. Por decisão do autor, o projeto passou primeiro a considerar ESP32 ou Raspberry Pi Zero e, na sessão do ENGENHEIRO DE HARDWARE de 2026-12-08, foi confirmado que **o projeto será montado com ESP32**.
- **Alternativas:** Arduino Nano (descartado), Raspberry Pi Zero (descartado).
- **Consequências:** circuito, BOM e firmware devem ser documentados para o ESP32; os resultados de bancada obtidos com o Nano precisam ser revalidados. `ESP 32 S3 Development Board 1.47 inch LCD Touch Screen 1.47 Inch Display 172x320 SD AXS5106L.`
- **Status:** aceita (modelo exato em aberto).

## TODO · Protocolo de comunicação pulseira↔app Wi-Fi
- **Status:** em aberto.
