# Acessibilidade
## Modo acessível
O modo acessível é ativado por predefinição.
O jogo apresenta texto natural na consola, permitindo
a leitura através do NVDA em execução no Windows.
São apresentados a pergunta, a categoria, o nível
e as quatro opções de resposta.
## Preparação da pergunta
Durante a preparação, o temporizador permanece parado.
1. Consultar a pergunta e as quatro opções.
2. Premir R e Enter para repetir, quando necessário.
3. Premir C e Enter depois de consultar toda a informação.
4. Premir novamente Enter para iniciar os 20 segundos.
5. Introduzir A, B, C ou D e premir Enter.
Uma tentativa de iniciar o tempo antes da confirmação
da consulta é bloqueada.
A leitura e a preparação não consomem o tempo destinado
à resposta.
Não é necessário aguardar um intervalo fixo depois de C.
## Modo visual
O modo visual tradicional permanece disponível
através do argumento --visual ou de JogarVisual.cmd
na distribuição Windows.
## Leitor de ecrã
O jogo não instala o NVDA nem altera as suas configurações.
A leitura auditiva das perguntas é realizada através
da apresentação natural na consola.
O mecanismo experimental de síntese SSML direta das
perguntas foi retirado do fluxo de execução da versão candidata.
## Validação
Foram realizados testes técnicos e auditivos com NVDA
em Windows 11 x64.
Foram verificadas a apresentação das perguntas,
a repetição, o bloqueio de Enter prematuro, a confirmação,
a temporização e a comunicação das respostas.
Os arranques acessível e visual foram também
validados automaticamente.
## Limitações
A validação auditiva baseia-se nos cenários efetivamente
executados e na avaliação manual da utilizadora.
A compatibilidade universal com outros leitores de ecrã
não foi validada.
Não é declarada certificação formal de acessibilidade.
