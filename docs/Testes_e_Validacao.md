# Testes e validação
## Ambiente
- Windows 11 x64.
- Compilador g++ com suporte para C++17.
- MinGW-w64.
- Windows PowerShell.
- NVDA nos testes auditivos.
## Compilação
19 unidades C++ compiladas com Wall, Wextra e Werror.
A arquitetura Windows x64 do executável candidato
foi confirmada.
## Motor integrado
- Duas partidas automáticas integralmente aprovadas.
- 40 respostas avaliadas.
- Modo acessível e modo visual testados.
- Identificação dos jogadores confirmada.
- Persistência local das pontuações confirmada.
- Pontuações guardadas coerentes com os resultados do motor.
## Validação auditiva integrada
- 11 de 11 testes técnicos aprovados.
- 8 de 8 avaliações manuais aprovadas.
- Bloqueio de Enter prematuro confirmado.
- Consulta e repetição sem consumo do tempo de resposta.
- Expiração medida: 20 016 milissegundos.
- Resposta rápida medida: 1 422 milissegundos.
## Versão candidata limpa
- Duas partidas automáticas de regressão aprovadas.
- 40 respostas avaliadas.
- Persistência aprovada nos dois modos.
- Nenhum ficheiro experimental de diagnóstico produzido.
## Validação final da versão candidata
- 6 de 6 testes técnicos aprovados.
- 6 de 6 avaliações manuais aprovadas.
- Utilização com NVDA confirmada.
- Encerramento normal confirmado.
- Executável aprovado preservado.
## Distribuição Windows x64
- Arranque acessível aprovado.
- Arranque visual aprovado.
- Execução dos arranques a partir de outra pasta.
- Teste de caminhos com espaços e acentos.
- 22 ficheiros do pacote confirmados.
- 21 correspondências de nomes e hashes SHA256 verificadas.
## Limitações
Os testes automáticos utilizaram entrada redirecionada.
A medição individual de tempos foi realizada na versão
integrada que ainda continha instrumentação experimental.
A versão limpa foi posteriormente validada através dos
testes de regressão e da avaliação manual com NVDA.
Alguns caracteres acentuados apresentaram diferenças
no registo da saída redirecionada durante os testes CMD.
A consola interativa foi anteriormente avaliada com NVDA.
A avaliação auditiva é manual e limitada aos cenários
executados.
Os resultados não constituem prova de ausência universal
de defeitos.
