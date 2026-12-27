# Avisos de componentes de terceiros
## Projeto
Quiz de Conhecimentos Gerais
Autora: Ana Rita Saraiva
O trabalho original da autora, incluindo o codigo e o banco de perguntas,
e disponibilizado sob a licenca MIT, apresentada no ficheiro LICENSE.
Os componentes de terceiros conservam os seus proprios direitos de autor,
licencas, excecoes e demais condicoes aplicaveis.
## Ambiente de compilacao
- Windows x64.
- MSYS2 MinGW-w64.
- GCC 15.2.0, Rev11.
- C++17.
- Ligacao estatica das bibliotecas de runtime selecionadas.
- MinGW-w64 13.0.0.r505.g7d006b2ea-1, conforme os pacotes instalados auditados.
## GCC e bibliotecas de runtime
Os textos originais recuperados do ambiente de compilacao encontram-se em
licencas_terceiros/gcc-libs.
A excecao GCC Runtime Library Exception 3.1 deve ser considerada juntamente
com a GPL e as condicoes efetivamente aplicaveis a cada componente.
Referencia oficial:
https://gcc.gnu.org/onlinedocs/libstdc++/manual/license.html
## MinGW-w64
Os avisos recuperados do runtime e dos cabecalhos encontram-se em:
- licencas_terceiros/crt
- licencas_terceiros/headers
Os avisos originais do runtime sao mantidos integralmente, sem alteracoes.
## Winpthreads
Os textos recuperados encontram-se em:
- licencas_terceiros/libwinpthread
- licencas_terceiros/winpthreads
## Componentes do Windows
A tabela de importacoes do executavel aprovado identifica:
- KERNEL32.DLL
- MSVCRT.DLL
- USER32.DLL
Estas DLLs do sistema operativo nao sao incluidas no pacote.
## Acessibilidade
O modo acessivel apresenta as perguntas e mensagens na consola, permitindo
a leitura atraves de um leitor de ecra, como o NVDA.
O NVDA e os seus componentes binarios nao sao distribuidos com este jogo.
## Evidencias e limites da auditoria
A compilacao de referencia foi reproduzida com sucesso. Os executaveis
coincidiram apos normalizacao exclusiva da marca temporal COFF e do checksum
do cabecalho PE.
A ligacao bem-sucedida solicitou stdc++, gcc, gcc_eh, mingw32, mingwex, msvcrt,
kernel32, pthread, advapi32, shell32 e user32.
Esta lista identifica entradas solicitadas ao linker, nao uma enumeracao
exaustiva dos membros efetivamente incorporados.
Os treze documentos de terceiros foram preservados por precaucao.
A sua inclusao nao implica que todos os componentes descritos tenham sido
incorporados no executavel.
A verificacao tecnica nao substitui a avaliacao das condicoes de licenciamento
e de eventuais obrigacoes adicionais relativas ao codigo-fonte de terceiros.
