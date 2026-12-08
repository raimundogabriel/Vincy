# Validação de Bancada

## Eventos sonoros já reconhecidos

Fonte: PDF (§3). Os cinco eventos foram "reconhecidos corretamente com padrões distintos de vibração" no protótipo com **Arduino Nano**. O PDF não descreve os padrões nem atribui a urgência de cada som.

| Evento | Padrão vibratório | Urgência | Resultado (Nano) | Revalidado no ESP32 |
|---|---|---|---|---|
| Buzina | `TODO` | `TODO` (PDF cita como exemplo de emergência) | reconhecido | pendente |
| Sirene | `TODO` | `TODO` (PDF cita como exemplo de emergência) | reconhecido | pendente |
| Alarme | `TODO` | `TODO` | reconhecido | pendente |
| Telefone | `TODO` | `TODO` | reconhecido | pendente |
| Batida na porta | `TODO` | `TODO` (PDF cita como exemplo de aviso rotineiro) | reconhecido | pendente |

Notas:
- Os padrões serão configuráveis pelo usuário no app, conforme a categoria e o nível de urgência (fato, PDF §2). Os padrões da tabela devem ser os **padrões padrão (de fábrica)** usados no protótipo.
- Para documentar cada padrão, registrar: número de pulsos, duração de cada pulso (ms), intervalo entre pulsos (ms), repetições e intensidade (PWM), se houver.

## Condições do teste

`TODO`: o PDF não descreve as condições do teste no Nano. Registrar:
- Distância entre a fonte sonora e a pulseira: `TODO`
- Ruído de fundo (ambiente e nível aproximado em dB): `TODO`
- Origem dos sons (gravação em alto-falante ou fonte real): `TODO`
- Método de reconhecimento (limiar de amplitude, frequência/FFT, modelo treinado): `TODO`
- Número de repetições por som e taxa de acerto: `TODO`
- Versão do firmware usada: `TODO`

## Próximos testes

Fonte dos itens 2 a 6: PDF §4. Critérios numéricos de aprovação ainda em aberto (`TODO`, alinhar com o AUDITOR DE SISTEMAS).

1. **Revalidação no ESP32**: repetir o reconhecimento dos 5 sons na placa alvo, nas mesmas condições do teste com o Nano (pré-requisito para os demais testes).
2. **Latência som→vibração**: medir o tempo entre o início do som e o início da vibração (ex.: gravar áudio e vibração juntos e comparar). Meta: `TODO`.
3. **Alcance**: taxa de reconhecimento a 1, 3, 5 e 10 m de cada um dos 5 sons. Meta: `TODO`.
4. **Robustez a ruído de fundo**: taxa de falso positivo e falso negativo sob diferentes níveis de ruído (silêncio, ambiente doméstico, sala de aula, rua). Níveis em dB: `TODO`.
5. **Consumo e autonomia**: corrente em escuta, com rádio ativo e durante o alerta, e autonomia real com a bateria escolhida (ver `CIRCUITO.md`).
6. **Usabilidade com pessoas surdas** da comunidade escolar: conforto da pulseira, capacidade de distinguir os padrões táteis e utilidade prática.
7. **Interferência do motor no sensor**: verificar se a vibração ou o ruído elétrico do motor causa falsos disparos no microfone (risco de projeto, não citado no PDF).

## Perguntas em aberto ao autor

1. Qual o modelo exato do ESP32 (placa/DevKit) que será usado?
2. Qual o modelo do sensor de som do protótipo? A saída é analógica, digital (limiar) ou I2S? Opera em 3,3 V ou 5 V?
3. Qual o modelo, a tensão e a corrente do motor de vibração? No Nano, ele era ligado direto no pino, via transistor ou via módulo?
4. Quais pinos do Nano eram usados para o sensor e para o motor?
5. Como é cada um dos 5 padrões vibratórios (pulsos, durações, intervalos) e qual o nível de urgência de cada som?
6. Como os sons eram reconhecidos no protótipo (limiar, frequência/FFT, modelo treinado)? Em que condições foi o teste (distância, ruído)?
7. Qual bateria será usada e qual a autonomia alvo?
