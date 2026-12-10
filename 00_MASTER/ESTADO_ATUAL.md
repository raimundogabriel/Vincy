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

## Próxima ação prioritária
- **Persona:** ENGENHEIRO DE FIRMWARE / AUDITOR DE SISTEMAS
- **Tarefa:** montar a pulseira conforme `02_FIRMWARE/pulseira/README.md` (seção 7), rodar no Wokwi, calibrar os limiares com o gerador e depois com sons reais, medir consumo.

## Bloqueios
- Comprar os componentes sugeridos (INMP441, motor moeda 1027, BC337 + passivos) para o primeiro teste em hardware.
- Tela, Wi-Fi e I2S ainda não testados na placa real (só compilados).
- Padrões vibratórios do protótipo com Nano (se existirem) para comparar com a proposta atual.

## Última atualização
- 2026-12-09 · ENGENHEIRO DE FIRMWARE · firmware da pulseira criado em `02_FIRMWARE/pulseira/`.
