# Documentação técnica
## Tecnologia
- C++17.
- MinGW-w64.
- Compilador g++.
- Windows x64.
- API de consola Windows.
- Codificação UTF-8.
## Organização
- codigo: programa principal e motor do quiz.
- include: ficheiros de cabeçalho.
- src: módulos auxiliares.
- perguntas: banco de perguntas.
- docs: documentação.
- build.ps1: compilação.
## Entrada e temporização
O motor disponibiliza mecanismos de leitura da consola
e entrada redirecionada.
A gestão temporal utiliza uma referência monotónica.
No modo acessível, a preparação da pergunta ocorre
antes do início do temporizador.
## Persistência
As pontuações são guardadas localmente.
Os registos incluem identificação do jogador, nível,
pontos, respostas certas, total e percentagem.
## Compilação
São compiladas 19 unidades C++.
A compilação utiliza C++17 e verifica os avisos
através das opções Wall, Wextra e Werror.
## Componentes legados
Alguns módulos auxiliares relacionados com a síntese
NVDA permanecem no código-fonte.
A síntese direta das perguntas não integra
o fluxo da versão candidata.
Os mecanismos experimentais de captura e registo
temporal foram removidos do motor.