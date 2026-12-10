# Aquisição de Áudio

> Implementado em `02_FIRMWARE/pulseira/` (ver `README.md` de lá, seções 1 e 2).

## Estratégia
- Microfone INMP441 via I2S, 16 kHz, 24 bits (convertido para escala de 16 bits em float).
- Blocos de 256 amostras (16 ms); análise com janela de Hann de 512 amostras (32 ms, sobreposição de 50%).
- Na simulação (Wokwi), o áudio é sintetizado pelo firmware com os mesmos sons do gerador.

## Restrições da plataforma ESP32-S3
- Microfone digital: dispensa o ADC (ruidoso e sujeito a interferência do motor e do rádio).
- Uso de RAM: ~38 kB globais; CPU: uma FFT de 512 pontos a cada 16 ms.
- Pinos: SCK GPIO4, WS GPIO5, SD GPIO6 (livres na placa Waveshare; ver `01_HARDWARE/CIRCUITO.md`).

## Interface com o sensor
- Limiares iniciais em `02_FIRMWARE/pulseira/config.h`; calibrar com o modo diagnóstico (`d` no serial).
