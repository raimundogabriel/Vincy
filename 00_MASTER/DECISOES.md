# Registro de Decisões de Engenharia (ADR simplificado)

Formato: data · decisão · contexto · alternativas consideradas · consequências.

## 2026-12-08 · Plataforma embarcada: ESP32 (substitui Arduino Nano)
- **Contexto:** o documento original descreve o protótipo com Arduino Nano. Por decisão do autor, o projeto passou primeiro a considerar ESP32 ou Raspberry Pi Zero e, na sessão do ENGENHEIRO DE HARDWARE de 2026-12-08, foi confirmado que **o projeto será montado com ESP32**.
- **Alternativas:** Arduino Nano (descartado), Raspberry Pi Zero (descartado).
- **Consequências:** circuito, BOM e firmware devem ser documentados para o ESP32; os resultados de bancada obtidos com o Nano precisam ser revalidados. `ESP 32 S3 Development Board 1.47 inch LCD Touch Screen 1.47 Inch Display 172x320 SD AXS5106L.`
- **Status:** aceita. Modelo: Waveshare ESP32-S3-Touch-LCD-1.47 (placa do Enzo).

## 2026-12-09 · Comunicação pulseira↔app: Wi-Fi + JSON agora, BLE depois
- **Decisão do autor:** começar com Wi-Fi + JSON e melhorar depois (BLE, por consumo).
- **Implementação:** WebSocket + `/status` + página de teste, sem biblioteca extra (`02_FIRMWARE/pulseira/rede.h`).
- **Status:** aceita.

## 2026-12-09 · LCD mostra o som reconhecido
- **Decisão do autor:** sim. Tela de alerta na cor da urgência por 8 s; repouso com luz de fundo a 10%.
- **Status:** aceita.

## 2026-12-09 · Componentes sugeridos (aguardando compra)
- Microfone INMP441 (mais comum; consumo irrelevante frente ao ESP32). Motor moeda ERM 1027 3 V. Driver BC337 primeiro (disponível), DRV2605L se os padrões curtos não ficarem distinguíveis.
- **Status:** proposta aceita como ponto de partida; modelos ainda não comprados.

## 2026-12-09 · Microfone INMP441 (I2S) e classificador por regras (propostas)
- **Contexto:** a pulseira precisa distinguir 5 sons; o ESP32-S3 da placa tem só GPIO1–11 livres.
- **Decisão (proposta, aguardando OK do autor):** microfone digital INMP441 em I2S (GPIO4/5/6); classificação embarcada por regras sobre FFT; motor ERM por BC337 + diodo (GPIO7) ou DRV2605L (I2C do touch); firmware em C/C++ (Arduino-ESP32).
- **Alternativas:** MAX9814 / KY-037 analógicos (ADC ruidoso, não distinguem 5 sons); modelo treinado (precisa de gravações que ainda não existem).
- **Consequências:** ver `02_FIRMWARE/pulseira/README.md`. Wokwi não simula microfone I2S: simulação usa áudio sintético gerado no firmware.
