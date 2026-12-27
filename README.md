# Quiz de Conhecimentos Gerais
Jogo de consola desenvolvido em C++, orientado para a
inclusão e a acessibilidade digital.
O projeto permite jogar individualmente ou com vários jogadores,
combinando conhecimentos gerais, níveis de dificuldade,
temporização e persistência local das pontuações.
**Autora:** Ana Rita Saraiva.
**Plataforma validada:** Windows 11 de 64 bits.
## Funcionalidades
- Modo acessível ativado por predefinição.
- Modo visual tradicional.
- Leitura natural da consola, testada com NVDA.
- Partidas individuais ou com vários jogadores.
- Três níveis de dificuldade: iniciante, intermédio e avançado.
- Cinco categorias de conhecimentos gerais.
- Banco de 150 perguntas distribuídas por 15 ficheiros.
- Seleção aleatória de 20 perguntas por nível.
- Quatro opções de resposta por pergunta.
- Temporizador de 20 segundos.
- Repetição das perguntas antes da temporização, no modo acessível.
- Pontuação, progressão de nível e classificação dos jogadores.
- Gravação local das pontuações.
## Categorias
- Ciências.
- Desporto.
- Informática.
- Literatura.
- Matemática.
## Acessibilidade
O modo acessível foi desenvolvido para permitir a utilização
do jogo através do teclado e de um leitor de ecrã.
O NVDA deve estar em execução quando for necessária
a leitura auditiva da consola.
O jogador pode consultar e repetir a pergunta sem consumir
o tempo destinado à resposta.
- R e Enter: repetir a pergunta e as quatro opções.
- C e Enter: confirmar que toda a informação foi consultada.
- Enter adicional: iniciar o temporizador.
- A, B, C ou D e Enter: responder à pergunta.
O temporizador não começa enquanto a preparação da pergunta
não estiver concluída.
O jogo não altera as configurações pessoais do NVDA.
A compatibilidade universal com outros leitores de ecrã
não foi validada.
## Requisitos para compilação
- Windows de 64 bits.
- Windows PowerShell.
- Compilador g++ com suporte para C++17.
- MinGW-w64, utilizado no ambiente de desenvolvimento.
O compilador deve estar disponível no PATH ou ser indicado
explicitamente através do parâmetro Compiler.
A partir da pasta principal do projeto:
    .\build.ps1
Para indicar o caminho do compilador, utilizar:
    .\build.ps1 -Compiler "C:\caminho\para\g++.exe"
Substituir o caminho do exemplo pela localização real
do compilador instalado.
O executável será produzido na pasta build.
## Execução a partir do código-fonte
Manter a pasta perguntas na pasta principal do projeto
e executar os seguintes comandos a partir dessa pasta.
Modo acessível:
    .\build\quiz.exe
Modo visual:
    .\build\quiz.exe --visual
Ajuda:
    .\build\quiz.exe --ajuda
## Execução da distribuição Windows
O pacote Windows x64, quando disponibilizado, reúne o executável,
o banco de perguntas, os arranques e o manual do jogador.
Extrair todo o ZIP para uma pasta com permissões de escrita.
- Jogar.cmd: iniciar no modo acessível.
- JogarVisual.cmd: iniciar no modo visual.
Manter a pasta perguntas junto do executável distribuído.
## Estrutura do projeto
- codigo: programa principal e motor do quiz.
- include: ficheiros de cabeçalho.
- src: implementação dos módulos auxiliares.
- perguntas: banco de perguntas.
- docs: documentação.
- build.ps1: script de compilação.
## Documentação
- [Manual do jogador](docs/Manual_do_Jogador.md)
- [Acessibilidade](docs/Acessibilidade.md)
- [Documentação técnica](docs/Documentacao_Tecnica.md)
- [Testes e validação](docs/Testes_e_Validacao.md)
## Proteção dos dados
As pontuações são guardadas localmente em pontuacoes.txt.
Os dados pessoais, os ficheiros de diagnóstico,
os executáveis e os artefactos de compilação
não são incluídos no controlo de versões.
## Estado do projeto
Versão candidata a lançamento, validada em Windows x64.
O motor, a acessibilidade, a persistência e os dois
arranques da distribuição foram testados.
A publicação definitiva está por concluir.
## Licença
O código e o banco de perguntas da autoria de Ana Rita Saraiva
são disponibilizados sob a licença MIT.
Copyright (c) 2026 Ana Rita Saraiva.
Consultar o ficheiro [LICENSE](LICENSE).
As licenças aplicáveis a componentes de terceiros mantêm-se
independentes da licença deste projeto.
## Demonstração dos modos de jogo
O projeto disponibiliza capturas reais dos modos acessível
e visual, incluindo o menu principal e a apresentação
das perguntas.
Todas as imagens incluem textos alternativos e descrições
acessíveis.
[Consultar as capturas demonstrativas e respetivas descrições](docs/Capturas.md)
## Componentes de terceiros
Os avisos e as licencas dos componentes utilizados na compilacao
encontram-se em [Avisos de componentes de terceiros](AVISOS_TERCEIROS.md).
Os textos originais relevantes sao preservados na pasta
[licencas_terceiros](licencas_terceiros/).
A licenca MIT do projeto nao substitui as licencas dos componentes
de terceiros.
