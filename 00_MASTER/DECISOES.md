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

## 2026-12-10 · Revisão v1.1: pulseira preparada para bateria
- **Contexto:** análise a fundo (`reports/Pulseira Vincy com bateria.md`) mostrou: carregador da placa desenhado para ~2 A (R18 82 kΩ), placa sem proteção/chave, 3,3 V fora da especificação com picos de Wi-Fi abaixo de ~3,5 V de bateria, leitura da bateria aceitando valores corrompidos do ADC2 e modo AP sem saída (~3× o consumo).
- **Decisão (pedido do autor: "corrija os erros" e atualize hardware e firmware):** bateria Li-Po ~500 mAh com proteção, chave no BAT+, R18 corrigido para 150–300 mA de carga, 100 µF + 1N5819 no motor; firmware com leitura robusta, avisos e desligamento em 3,35 V (religa acima de 3,50 V), AP com tempo de 3 min, Wi-Fi a 11 dBm (8,5 dBm com bateria fraca), motor com tensão compensada e chute de partida, tela apagada entre alertas (botão BOOT acende), registro de brownouts.
- **Alternativas:** BLE no lugar do Wi-Fi (economiza pouco, o ESP32 precisa ficar acordado para ouvir; continua para depois); light sleep automático (inviável com I2S contínuo no Arduino 2.0.14).
- **Consequências:** valores estimados, a confirmar com o plano de testes de bancada do relatório.
