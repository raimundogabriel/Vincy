# Estado Atual

> Atualize este arquivo a cada handoff. É a fonte de verdade do progresso.

## Concluído
- Protótipo físico funcional com estrutura impressa em 3D (Arduino Nano).
- Cinco eventos sonoros reconhecidos em bancada, com padrões vibratórios distintos: buzina, sirene, alarme, telefone, batida na porta.
- Aplicativo móvel em desenvolvimento (seleção de categorias, níveis de urgência e padrões vibratórios).
- Plataforma alvo definida: **ESP32** (modelo exato em aberto). Ver `DECISOES.md`.
- `01_HARDWARE/` documentado: diagrama em blocos, pinagem proposta para ESP32, levantamento de alimentação/autonomia, BOM com lacunas explícitas e plano de testes de bancada.

- Projeto auxiliar no Wokwi em `02_FIRMWARE/wokwi/` (ESP32-S3, Arduino C++): gerador dos 5 sons de teste (um botão por som, alto-falante via PWM, volume no potenciômetro). Serve de fonte sonora para os testes do projeto principal.

## Próxima ação prioritária
- **Persona:** ENGENHEIRO DE FIRMWARE
- **Tarefa:** iniciar `02_FIRMWARE/AQUISICAO.md` e `02_FIRMWARE/PADROES_VIBRATORIOS.md` com base em `01_HARDWARE/CIRCUITO.md`, usando a pinagem **proposta** (sensor em GPIO34/ADC1 e motor em GPIO25/PWM via driver) como premissa até a confirmação do autor.

## Bloqueios
- Perguntas em aberto ao autor (lista completa em `01_HARDWARE/VALIDACAO_BANCADA.md`). As que mais bloqueiam o firmware:
  - Modelo e tipo de saída do sensor de som (analógica, digital ou I2S). Define o método de aquisição.
  - Descrição dos 5 padrões vibratórios e da urgência de cada som.
  - Método de reconhecimento usado no protótipo (limiar, FFT ou modelo treinado).
  - Modelo exato do ESP32.
- `00_MASTER/SKILLS.md` ainda descreve a plataforma como "ESP32 ou Raspberry Pi Zero" (fora do escopo desta persona; ajustar em sessão de manutenção).

## Última atualização
- 2026-12-08 · ENGENHEIRO DE HARDWARE · handoff para ENGENHEIRO DE FIRMWARE.
