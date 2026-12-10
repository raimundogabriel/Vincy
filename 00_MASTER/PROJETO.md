# Projeto Vincy

## Objetivo
Desenvolver e validar o circuito eletrônico e a integração embarcada da pulseira assistiva Vincy, que converte sons específicos em padrões vibratórios diferenciados para pessoas surdas ou com deficiência auditiva.

## Escopo do repositório
- **Dentro:** circuito, firmware embarcado, protocolo de comunicação pulseira↔app, plano de testes de bancada.
- **Fora:** desenvolvimento da interface do aplicativo móvel (apenas seus requisitos de integração são considerados).

## Stack atual
- Plataforma embarcada: **ESP32** — `ESP 32 S3 Development Board 1.47 inch LCD Touch Screen 1.47 Inch Display 172x320 SD AXS5106L`
- Sensor: microfone digital **INMP441** (I2S) — proposta; justificativa em `02_FIRMWARE/pulseira/README.md`
- Atuador: motor de vibração tipo moeda 1027 (ERM 10 mm, 3 V) com driver BC337 + diodo ou módulo DRV2605L — proposta
- Comunicação pulseira↔app: Wi-Fi + JSON por WebSocket (BLE no futuro, para economizar bateria)
- Tela: LCD da placa mostra o som reconhecido
- Firmware: C/C++ (Arduino-ESP32) em `02_FIRMWARE/pulseira/`
- Simulação: Wokwi (pulseira com áudio sintético em `02_FIRMWARE/pulseira/wokwi/`; gerador de sons em `02_FIRMWARE/wokwi/`)

## Referências
- Documento original em `05_DOC_ORIGINAL/`.
- Autoria original: Esther Vilma Santos Maseli, Enzo Marinelli Calfo, Maria Luiza dos Santos Souza. Orientação: Joice Caroline da Silva Skrock e Gabriel dos Santos Raimundo. Instituição: FIRJAN SENAI Maracanã (RJ).

## Personas
Ver `SKILLS.md`. Personas ativas: ENGENHEIRO DE HARDWARE, ENGENHEIRO DE FIRMWARE, AUDITOR DE SISTEMAS.
