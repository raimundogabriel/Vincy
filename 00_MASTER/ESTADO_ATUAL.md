# Estado Atual

> Atualize este arquivo a cada handoff. É a fonte de verdade do progresso.

## Concluído
- Protótipo físico funcional com estrutura impressa em 3D (Arduino Nano).
- Cinco eventos sonoros reconhecidos em bancada, com padrões vibratórios distintos: buzina, sirene, alarme, telefone, batida na porta.
- Aplicativo móvel em desenvolvimento (seleção de categorias, níveis de urgência e padrões vibratórios).
- Plataforma alvo definida: **ESP32** (modelo exato em aberto). Ver `DECISOES.md`.
- `01_HARDWARE/` documentado: diagrama em blocos, pinagem proposta para ESP32, levantamento de alimentação/autonomia, BOM com lacunas explícitas e plano de testes de bancada.

- Projeto auxiliar no Wokwi em `02_FIRMWARE/wokwi/` (ESP32-S3, Arduino C++): gerador dos 5 sons de teste (um botão por som, alto-falante via PWM, volume no potenciômetro). Serve de fonte sonora para os testes do projeto principal.
- **Firmware da pulseira** em `02_FIRMWARE/pulseira/` (2026-12-09): INMP441 (I2S) → FFT → classificador de regras dos 5 sons → padrões vibratórios (BC337 ou DRV2605L). Pinagem refeita para a Waveshare ESP32-S3-Touch-LCD-1.47 sem conflito com LCD/touch/SD. Modo de simulação para Wokwi (áudio sintético). Teste no PC: 101/120 acertos, 0 confusões, 0 disparos falsos. Tela (alerta por cor de urgência) e Wi-Fi + JSON (WebSocket, página de teste) adicionados no mesmo dia. Compila no core 2.0.14. **Ainda não testado em hardware.**
- **Análise de bateria e revisão v1.1** (2026-12-10): `reports/Pulseira Vincy com bateria.md` (~44 mA na rede de casa, ~125 mA no AP; 500 mAh ≈ 9 h). Firmware: leitura robusta da bateria (`bateria.h`), avisos e desligamento em 3,35 V, AP com tempo limite, Wi-Fi a 11 dBm, motor com tensão compensada, tela apagada entre alertas, registro de brownouts. Hardware: bateria 500 mAh com proteção, chave no BAT+, R18 do carregador a corrigir, 100 µF + 1N5819 no motor (`01_HARDWARE/BOM.md`, `CIRCUITO.md`).

## Próxima ação prioritária
- **Persona:** ENGENHEIRO DE FIRMWARE / AUDITOR DE SISTEMAS
- **Tarefa:** medir o R18 da placa e ajustar o carregador **antes** de ligar a bateria; montar a pulseira conforme `02_FIRMWARE/pulseira/README.md` (seção 7); medir o consumo real (plano de 10 testes do relatório de bateria); calibrar os limiares com o gerador e depois com sons reais.

## Bloqueios
- Comprar os componentes da `01_HARDWARE/BOM.md` v1.1 (bateria com proteção, chave, INMP441, motor 1027, BC337 + passivos).
- Valor real do R18 (corrente de carga) desconhecido: pode ser 82 kΩ (~2 A).
- Tela, Wi-Fi e I2S ainda não testados na placa real (só compilados).
- Padrões vibratórios do protótipo com Nano (se existirem) para comparar com a proposta atual.

## Última atualização
- 2026-12-10 · ENGENHEIRO DE FIRMWARE/HARDWARE · revisão v1.1 para funcionar na bateria.
