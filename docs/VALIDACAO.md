# Validação das versões de teste

Este é um registro histórico cumulativo. Pendências e hipóteses nas entradas antigas descrevem aquela etapa, não o estado atual. Consulte [Estado atual](ESTADO_ATUAL.md) e [o índice de versões](versoes/INDICE.md) para localizar a conclusão mais recente.

Os resultados abaixo foram obtidos no computador em 5 de dezembro de 2026. A compatibilidade com PS4 12.52 e a versão do GoldHEN do usuário continuam pendentes de teste físico.

| Verificação | Resultado |
| --- | --- |
| Parsing HTTP e JSON | 30 verificações aprovadas |
| Resolução de links | 32 verificações aprovadas |
| Operações e proteção de arquivos | 16 verificações aprovadas |
| Motor de downloads com servidor local | 47 verificações aprovadas |
| Persistência de configurações | 7 verificações aprovadas |
| API integrada | Download real de 8 MiB, hash dos bytes, renomeação, cópia, exclusão, confinamento de caminhos, bloqueio de origem externa e encerramento aprovados |
| Interface no Chromium | Download real, criação e navegação de pastas, escolha de destino e exclusão aprovados; sem erros JavaScript observados |
| Layout | Inspecionado em 1280 px e 390 px; sem transbordamento horizontal no teste móvel |
| Compilação PS4 | OpenOrbis 0.5.4 com Clang e LLD 18; `-Wall -Wextra -Werror` |
| PKG | Gerado com `create-fself`, `create-gp4` e `PkgTool.Core`; hashes e assinaturas aceitos por `pkg_validate` |

O teste do motor cobre transferência segmentada, servidor sem suporte a Range, conexões interrompidas, pausa, retomada e mudança do arquivo remoto. O modo de computador usa HTTP; o backend HTTPS do PS4 exige validação no console.

As capturas locais ficam em `build/screenshots`. A página testada usa o servidor e o motor reais, sem progresso ou arquivos simulados.

O primeiro PKG restringe operações de arquivos à pasta de downloads. Não inclui extração, instalação de outros pacotes, USB, página incorporada à aplicação ou serviço em segundo plano.

## Resultado no console e investigação b2

O usuário confirmou a instalação da versão 0.1.0 no PS4 12.52, mas a abertura apresentou a mensagem de dados corrompidos. Não houve notificação do aplicativo nem código CE informado. A falha de execução prevalece sobre a validação local anterior; sua causa ainda não está confirmada.

A revisão 0.1.1 b2 inclui o módulo de informações `right.sprx` presente no exemplo oficial OpenOrbis e notificações antes das etapas de inicialização do gerenciador. O módulo serve à tela de informações; a ausência dele não foi comprovada como causa da falha de abertura. O conversor `create-fself` da toolchain já tem o mesmo SHA-256 da versão oficial 1.3, portanto não foi substituído.

O pacote separado **PS4DM Boot Probe b2**, título `PSDM00005`, liga somente com libc estática e `libkernel` e chama uma notificação seguida de espera. Ele permite testar a abertura sem dependências de rede nem código do gerenciador.

Ambos os builds passaram em `pkg_validate` e na checagem adicional de manifesto, alinhamento e sobreposição de segmentos, ponto de entrada, parâmetros Orbis e correspondência SELF/OELF. O teste de regressão aceita ambos e rejeita manifesto sem módulo, ponto de entrada inválido e SELF divergente. A extração do diagnóstico confirmou a presença do módulo e o hash do `eboot.bin`. O teste integrado da API também passou após as alterações de inicialização.

## Resultado b2 e correção do pacote b3

O usuário enviou fotos dos dois aplicativos b2 com a mesma mensagem de dados corrompidos. O diagnóstico mínimo também não abriu; a falha compartilhada concentra a investigação no runtime, no pacote e no ambiente de execução.

Os pacotes anteriores omitiram `sce_module/libc.prx` e `sce_module/libSceFios2.prx`, presentes no exemplo oficial `hello_world`. A revisão b3 inclui esses dois stubs OpenOrbis e a validação passa a rejeitar a ausência de qualquer um deles no manifesto. A omissão é confirmada; sua relação causal com a falha no console ainda depende do teste b3.

O `eboot.bin` do diagnóstico b3 é idêntico ao b2: SHA-256 `8e9308e570b52d9cb3f008171f213a7691a37ecd3dcb8d5eea821b5a1869fb5c`. Assim, o próximo teste altera o pacote e seus metadados, preservando o código executado. A mensagem de sucesso dentro desse diagnóstico ainda contém b2 por esse motivo.

A extração do PKG b3 confirmou os dois módulos de runtime com hashes iguais aos da distribuição OpenOrbis. O diagnóstico e o gerenciador passaram em `pkg_validate` e no teste de regressão do empacotamento. A execução no PS4 permanece pendente.

O usuário confirmou que outro homebrew abriu normalmente na mesma sessão. A foto do loader identifica Hen Loader LP v1.0, baseado no GoldHEN 2.4b18.7, e firmware 12.52.

## Comparação com o Remote PKG Installer do usuário

Arquivo fornecido: `PS4_FLTZ00003_v1.02.pkg`, 4.259.840 bytes, SHA-256 `5a940daa69d04ac3286d42903df0547846b641e6f4d3f6b02b605828990f9b3c`. O usuário confirmou que esse homebrew abre no mesmo console. A inspeção usou uma cópia em `/tmp`; o hash do original foi conferido novamente e permaneceu igual.

O pacote foi extraído e passou no `pkg_validate`. Os metadados abaixo foram lidos do `param.sfo` real, não deduzidos pelo nome do arquivo:

| Campo | Remote PKG Installer fornecido | Diagnóstico b3 |
| --- | --- | --- |
| TITLE_ID | FLTZ00003 | PSDM00005 |
| APP_TYPE | 1 | 1 |
| APP_VER e VERSION | 01.00 | 0.02 |
| CATEGORY | gde | gd |
| ATTRIBUTE | 0x12 | 0 |
| SYSTEM_VER | 0x01000000 | 0 |
| FORMAT | obs | ausente |
| PARENTAL_LEVEL | 1 | ausente |

Apesar do nome v1.02, o SFO do arquivo fornecido informa versão 01.00. A extração contém `eboot.bin`, `sce_discmap.plt`, `sce_sys/about/right.sprx` e `sce_sys/keystone`; não contém os dois stubs de runtime OpenOrbis. Isso não invalida a inclusão deles no nosso build: o Remote PKG Installer usa outra cadeia de compilação e imports, enquanto o nosso usa a libc estática OpenOrbis. Não se deve concluir que todos os PKGs precisem dos mesmos módulos.

O código original está em [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer). Seu Makefile usa ferramentas `orbis-*` e um `AUTH_INFO` específico. O ELF fornecido também contém nomes de stubs dessa cadeia. O repositório não publicou releases na consulta realizada; não foi estabelecida uma correspondência binária entre esse PKG e um commit específico. Nenhum executável ou biblioteca do pacote do usuário foi incorporado ao nosso aplicativo.

As diferenças de categoria, atributos, versão e identidade do SELF foram registradas. A confirmação de abertura do diagnóstico b3, registrada abaixo, permite manter os metadados de categoria do nosso build nesta etapa.

## Abertura do diagnóstico b3 confirmada no PS4

Em 5 de dezembro de 2026, o usuário enviou uma foto da notificação `PS4DM diagnostico b2: executavel abriu. Pode fechar este aplicativo.` após testar o pacote b3. O executável foi carregado e chegou ao ponto que envia a notificação.

O executável é idêntico ao do diagnóstico b2 que falhava; o pacote b3 acrescenta os stubs `libc.prx` e `libSceFios2.prx`, além de atualizar nome e versão de instalação. O resultado sustenta a correção de empacotamento para esse diagnóstico, sem determinar qual stub individual era necessário.

Esse teste confirma abertura e notificação no PS4 12.52 do usuário. Não confirma o servidor web, acesso a `/data`, HTTPS, downloads ou gerenciamento de arquivos. O próximo teste é o gerenciador completo `PS4-Download-Manager-0.1.2-b3-test.pkg`, que inclui os mesmos módulos. A extração desse pacote também confirmou a presença dos dois módulos e a correspondência do `eboot.bin` com o build local.

## Servidor b3 acessível no PS4 e ajustes b4

O usuário confirmou que o gerenciador completo abriu e que a página apareceu no computador em `http://192.0.2.10:8130`. Consultas diretas e somente de leitura a `/ping`, `/api/state`, `/api/fs/roots` e `/api/log` responderam HTTP 200. O estado identifica plataforma `ps4`, versão 0.1.2 e build 3. O log registra 121 certificados carregados e inicialização do servidor na porta 8130. Nenhum download ou operação de arquivo foi iniciado nesse teste remoto.

A resposta de raízes indicou zero bytes livres e totais, e duas consultas separadas por dois segundos continuaram com `uptime: 0`. O código da libc OpenOrbis explica o primeiro problema: em `src/stat/statvfs.c`, a conversão para a estrutura de saída é excluída no build PS4. Para o tempo, o cabeçalho da toolchain define IDs Linux enquanto `clock_gettime` é importado do sistema PS4.

O b4 usa `fstatfs` sobre um descritor aberto para ler os contadores de espaço diretamente; também evita a variante `statfs(path)`, cujo wrapper OpenOrbis retorna o descritor em vez do resultado da chamada. Resultados indisponíveis são representados por -1. O relógio passa a usar `sceKernelGetProcessTime`, convertido de microssegundos para milissegundos. A API de integração no computador também verifica espaço positivo e avanço do tempo.

Fontes: [statvfs OpenOrbis](https://github.com/OpenOrbis/musl/blob/master/src/stat/statvfs.c), [API libkernel OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/v0.5.4/include/orbis/libkernel.h).

O b4 foi compilado para PS4 e passou na validação do pacote no computador. A correção das leituras e o primeiro download ainda precisam ser verificados no console. A tela preta permanece esperada porque o aplicativo ainda não desenha uma interface nativa na TV.

## Resultado b4 no console e diagnóstico b5

Nova consulta a `192.0.2.10:8130` confirmou versão 0.1.3, build 4, com HTTP 200 no estado, raízes e log. O tempo de atividade passou de 221 para 223 segundos entre duas consultas separadas por dois segundos: a correção do relógio está confirmada nesse console.

O espaço continuou indisponível: `/api/fs/roots` retornou `free: -1` e `total: -1`. O b4 não registrava o resultado e o errno da consulta. Portanto, ainda não foi possível distinguir falha de abertura, recusa de permissão, erro da chamada ou contadores inválidos. Nenhum novo download ou alteração de arquivo foi executado remotamente.

O b5 registra os valores recebidos por `fstatfs`, preserva o errno antes de fechar o descritor e inclui `space_error` na resposta das raízes. A página mostra espaço indisponível com uma orientação específica quando a permissão for recusada. Esses ajustes tornam a falha observável; não representam uma medição de espaço já corrigida no console.

Os testes locais de arquivos e API passaram. A API confirma contadores positivos e `space_error: null` no computador; o teste de navegador também verifica a mensagem para uma resposta de espaço recusado. A execução b5 no PS4 e a leitura do novo log continuam pendentes.

## Permissão negada confirmada no b5 e integração b6

A consulta ao console confirmou versão 0.1.4, build 5. `/api/fs/roots` retornou `space_error: permission_denied`. O log mostrou `fd=18 result=-1 errno=1`, com contadores ainda zerados: abrir a pasta funciona, mas `fstatfs` é recusado com `EPERM`. Isso confirma a recusa de permissão, sem indicar disco cheio ou provar qual política do sistema a causou.

O b6 integra a API pública da SDK GoldHEN 1.00 para consultar sua versão, guardar o backup de credenciais e solicitar permissões do próprio processo. A solicitação ocorre antes de iniciar as threads de trabalho; a restauração é solicitada depois que todas elas param no encerramento normal e também nos caminhos de falha de inicialização. A API e a pasta permitida do gerenciador de arquivos permanecem restritas a `/data/ps4dm/downloads`. A mudança de credenciais vale para o processo do aplicativo, não apenas para uma chamada de disco.

Referência: [GoldHEN SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/include/GoldHEN.h), [comandos oficiais](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/source/GoldHEN.c).

O adaptador não usa libjbc, offsets de firmware ou patches de kernel próprios. Se a versão da API for desconhecida ou o pedido falhar, mantém as permissões originais e registra o erro. Foram adicionados testes simulados de API indisponível, ABI desconhecida, recusa, idempotência, preservação do backup e repetição da restauração após falha. A aceitação pela versão de GoldHEN do usuário e a leitura do espaço no PS4 continuam pendentes de teste.

## Resultado b6 e compatibilidade da consulta de versão b7

O console respondeu com versão 0.1.5, build 6 e tempo de atividade de 97 segundos. O espaço continuou indisponível. O log registrou `GoldHEN SDK unavailable or unsupported (version=0xffffffff errno=256)`, seguido de continuidade com as permissões originais. O b6 não chegou a solicitar a mudança de credenciais.

O valor 256 corresponde a `GOLDHEN_SDK_VERSION` 0x100. Há um [relato no repositório oficial da SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/issues/7) do mesmo retorno em outro firmware; esse relato não é uma confirmação dos mantenedores. A observação direta no PS4 do usuário sustenta testar a mesma interpretação limitada aqui.

O b7 aceita somente a combinação exata `retorno=-1, errno=0x100` do comando de leitura de versão como SDK 1.00. Isso permite então chamar o comando oficial de solicitação de permissões. Nenhum erro de solicitação ou restauração de credenciais é reinterpretado como sucesso. ABI desconhecida, ENOSYS e outras falhas continuam recusadas.

Os testes simulados cobrem o retorno nativo observado, rejeição de outra versão pelo canal de erro e rejeição de errno=256 no comando de alteração de credenciais. Também foram repetidos os testes de restauração, backup, API integrada e estrutura do pacote. O b7 foi compilado e validado no computador; a solicitação efetiva de permissões e a leitura do espaço no PS4 continuam pendentes.

## Permissões e espaço confirmados no b7

O usuário relatou 361,2 GiB livres na página. A consulta direta ao console confirmou versão 0.1.6, build 7, com HTTP 200 no estado, raízes e log. O tempo de atividade era de 372 segundos, sem downloads ou trabalhos de arquivos em andamento.

`/api/fs/roots` retornou 387.828.142.080 bytes livres e 444.006.027.264 bytes totais, equivalentes a 361,19 GiB e 413,51 GiB, com `space_error: null`. A linha de diagnóstico registrou `result=0 errno=0`, bloco de 4096 bytes, 108.399.909 blocos totais e 94.684.605 disponíveis.

O log confirmou a interpretação da versão pelo canal errno=256 e a ativação das permissões pela SDK GoldHEN. Esse resultado valida a correção da leitura de espaço no PS4 do usuário. As operações de arquivos permanecem limitadas pela aplicação à pasta de downloads.

O teste remoto foi somente de leitura; não iniciou download, instalação, extração ou operações de arquivos. Downloads reais, HTTPS e restauração de credenciais no encerramento normal continuam pendentes de validação física. Após a mudança de permissões, o log ainda registra sucesso ao carregar os 121 certificados, mas a enumeração de CAs retorna -1; esse retorno sozinho não comprova sucesso ou falha de uma transferência HTTPS.

## Estudo do PS4 Xplorer fornecido

O arquivo `PS4_LAPY20009_v2.10.pkg` foi copiado para `/tmp` para inspeção. SHA-256 da cópia: `9350e11221eac874b3df6d08d610b2df6fdfc711b5c2d21008397a5f60a3bbad`. Seu SFO identifica `PS4-Xplorer 2.0`, título `LAPY20009`, `APP_VER 02.10`, `VERSION 01.00` e Content ID `ED1234-LAPY20009_00-PS4XPLORER200000`. Categoria `gd`, atributo 0x2 e atributo secundário 0x400. Esses metadados confirmam a identificação e a versão do arquivo, mas não o funcionamento do seu executável.

O [repositório do autor Lapy](https://github.com/Lapy055/PS4-Xplorer) contém um projeto Unity/C#. Em `Assets/Codigos/Controlador.cs`, a navegação usa operações `Directory` e `File`, com atalhos explícitos para `/mnt/usb0` e `/mnt/usb1`, seleção, cópia, movimentação, renomeação e exclusão. É uma referência de comportamento e navegação por controle; não foi estabelecida correspondência entre esse código público e o binário 02.10 fornecido.

A ferramenta PkgTool disponível leu as entradas e o SFO, mas a extração da imagem interna falhou com `inode 0 is corrupt`. Sua validação apontou divergências nos digests de conteúdo, parâmetros e PFS, embora aceitasse os digests gerais e as assinaturas do cabeçalho e da licença. Não foi possível atestar a integridade integral do arquivo por essa ferramenta nem determinar se as divergências são do arquivo ou de compatibilidade do leitor. Não foi usado como fonte de executáveis ou bibliotecas do nosso aplicativo.

## Preparação do download real e bloqueio de caminhos no b7

O console continuou respondendo com build 7 e espaço disponível, sem downloads ou trabalhos de arquivos. A consulta de pré-teste a `/api/fs/list?path=/data/ps4dm/downloads` retornou HTTP 409 e `folder outside the allowed drives`. Portanto, o download real não foi iniciado nessa etapa.

A [implementação realpath da libc OpenOrbis](https://github.com/OpenOrbis/musl/blob/master/src/misc/realpath.c) depende de `/proc/self/fd`, e o [readlink dessa libc](https://github.com/OpenOrbis/musl/blob/master/src/unistd/readlink.c) retorna ENOSYS no PS4. Isso impede o resolvedor POSIX usado pelo nosso confinamento de caminhos.

O b8 substitui esse resolvedor apenas no backend PS4 por resolução de componentes com o syscall nativo `readlink` 58. Preserva a resolução de links absolutos e relativos, trata `.` e `..`, limita cadeias de links e comprimento, exige existência dos caminhos e mantém a checagem das raízes permitidas. Erros de resolução continuam recusados; não há fallback que simplesmente aceite o caminho informado.

O algoritmo específico foi comparado a realpath no computador e testado com links relativos, absolutos, ciclos, destinos ausentes, limite de saída e tentativas de subir por um arquivo. A suíte de operações de arquivos também passa usando esse algoritmo. A listagem e o download no PS4 ainda precisam ser confirmados após instalar o b8.

O `make test` completo do b8 passou, incluindo a API integrada com o resolvedor específico ativado no computador: bytes de download, operações de arquivos, confinamento, checagem de origem e encerramento. Os testes de permissões e estrutura do pacote também passaram. O PKG foi compilado com avisos tratados como erros e validado pelo empacotador. Esses resultados não substituem a execução do novo syscall de resolução no console.

## Primeiro download real no console: b8

O teste remoto confirmou `/api/state` com versão 0.1.7, build 8. A listagem de `/data/ps4dm/downloads` retornou sucesso com a pasta vazia: a correção do resolvedor de caminhos está confirmada no console. A consulta de espaço continuou funcionando, com 387828137984 bytes disponíveis.

Foi servido pelo computador `192.0.2.9:8131` um arquivo determinístico de 16777216 bytes, `ps4dm-teste-b8-16MiB.bin`, solicitando quatro conexões. O PS4 realizou o probe `GET Range: bytes=0-0`, recebeu HTTP 206, reconheceu tamanho, ETag e suporte a intervalos. A API criou o download ID 1.

A transferência falhou antes da abertura dos segmentos: `cannot create the file (Permission denied)`, com zero bytes gravados. O log também registrou `queue.json not written (Permission denied)`. Uma tentativa separada de criar a pasta vazia `ps4dm-test-b8-dir` pela API recebeu a mesma recusa; a listagem seguinte permaneceu vazia. Portanto, há uma falha de escrita mais ampla, que também afeta a persistência da fila; não foi demonstrado um problema de conexão ou de suporte a intervalos. A causa das permissões de escrita ainda não foi estabelecida. Não foram executados testes HTTPS, integridade do arquivo final ou conexões simultâneas efetivas.

O servidor temporário foi encerrado após o teste. O download com falha foi preservado na interface, sem excluir arquivos do usuário ou encerrar o aplicativo do console. Os dados da API e as requisições do servidor estão em `docs/resultados/ps4-b8-download-http.json`. O SHA-256 registrado é do arquivo de origem; não representa verificação de um arquivo baixado no PS4.

## b9: comparação de escrita e reversão de perda de acesso

Ainda não foi estabelecido se o `Permission denied` do b8 vem da mudança de credenciais, de uma camada de biblioteca ou de outra restrição do sistema. O b9 verifica a escrita em `/data/ps4dm/downloads` e `/data/ps4dm/state` antes e depois de `permissions_init`, na thread principal e em uma thread nova que é encerrada antes de continuar. Cada teste usa um nome temporário exclusivo, nunca trunca um arquivo existente, grava e relê um byte, fecha e remove somente o arquivo que criou. Falhas de criação, I/O, fechamento e limpeza são registradas separadamente. Abertura por syscall direto é um comparativo diagnóstico; seu sucesso não mascara falha do caminho libc usado pelo downloader.

Se ambos os diretórios eram graváveis nos dois contextos antes da solicitação de permissões e deixarem de ser depois, o b9 chama a restauração oficial do backup GoldHEN e repete os testes antes de iniciar os trabalhadores. Não restaura com base em acesso anterior desconhecido, não altera permissões dos diretórios e não usa offsets de kernel. Falha de restauração é registrada e não tratada como sucesso. Se a restauração resolver a escrita, a consulta de espaço pode voltar a ser recusada. Nenhum valor antigo de espaço é apresentado como nova medição.

O teste `test_storage` usa diretórios temporários reais e simula a perda de acesso ao diretório de estado durante a mudança de credenciais. Verificou manutenção de acesso, restauração após perda, recusa de restauração, falha anterior ao pedido, SDK indisponível e limpeza dos arquivos de teste. O `make test` completo passou, incluindo as duas variantes da API integrada e os testes existentes de permissões. O executável PS4 foi compilado com `-Werror`, o PKG passou no `pkg_validate` e a estrutura passou em `tests/test_package.py`. A compilação foi feita com OpenOrbis 0.5.4 e LLVM 18, com dependências extraídas em `/tmp`; nenhum pacote foi instalado no sistema. A execução do b9 no console ainda está pendente.

## Resultado no console b9 e preparação b10

A consulta remota confirmou versão 0.1.8/build 9. Nas duas pastas, tanto na thread principal quanto na thread de teste, criação, escrita, releitura, fechamento e limpeza passaram antes da alteração de credenciais (uid/euid 1). Após a solicitação GoldHEN, a criação falhou com errno 13 nas duas pastas e em ambos os contextos (uid/euid 0). A abertura por syscall direto teve a mesma recusa. A proteção do b9 detectou a regressão e a restauração oficial teve sucesso: uid/euid voltou a 1 e todas as verificações de escrita passaram novamente. Portanto, a mudança de credenciais está confirmada como gatilho da perda de escrita nesse console; ainda não foi identificado o detalhe interno do controle de acesso do sistema.

Após a restauração, `/api/fs/list?path=/data/ps4dm/downloads` retornou HTTP 409 `folder outside the allowed drives`. A consulta de espaço voltou a `permission_denied`, conforme previsto. Nenhum novo download foi iniciado, pois o acesso pela validação de caminhos continuou bloqueado. Evidência: `docs/resultados/ps4-b9-storage.json`.

O resolvedor do b8/b9 tentava `readlink` em cada componente, mesmo em diretórios comuns. O b10 passa a inspecionar a entrada sem seguir links e só chama `readlink` quando o tipo é efetivamente link simbólico. A [libc OpenOrbis lstat](https://github.com/OpenOrbis/musl/blob/master/src/stat/lstat.c) depende de [fstatat](https://github.com/OpenOrbis/musl/blob/master/src/stat/fstatat.c), cujo backend PS4 retorna ENOSYS. Foi introduzido `path_lstat`, com syscall nativo 190 no PS4 e `lstat` POSIX no computador, também usado pelas operações de arquivos. Falhas de inspeção ou leitura de links continuam bloqueando o acesso; o confinamento à raiz não foi removido. A causa exata da falha de resolução no b9 não tem errno capturado; o b10 acrescenta esse diagnóstico nas verificações de inicialização.

Um teste específico recusa todas as chamadas `readlink`: caminhos comuns continuam resolvendo e links internos ou externos continuam recusados. Os testes anteriores preservam comparação com realpath, links relativos e absolutos, ciclos, destinos ausentes, limites e recusa de caminhos fora da raiz. O novo código ainda depende de validação no PS4 após a instalação do b10.

O `make test` completo do b10 passou, incluindo as duas variantes habituais da API. A API também passou separadamente com o resolvedor nativo ativado e todas as leituras de links recusadas: transferência de bytes no computador, operações de arquivos, confinamento, verificação de origem e encerramento. O executável PS4 foi compilado com `-Werror`, o pacote passou em `pkg_validate` e em `tests/test_package.py`. Esses testes não comprovam que o syscall lstat estará disponível com as credenciais originais no console; a nova verificação de resolução no log permitirá distinguir essa condição.

## Resultado do b10 e adaptação b11

A API confirmou versão 0.1.9/build 10. As verificações de resolução retornaram errno 1 (EPERM) antes do pedido de permissões e depois de sua restauração, nas threads principal e de teste. Com as credenciais elevadas, a resolução passou e a escrita falhou; após restaurar, a escrita passou e a resolução voltou a falhar. A listagem continuou HTTP 409 e a consulta de espaço ficou `permission_denied`. O download não foi iniciado. Evidência: `docs/resultados/ps4-b10-storage.json`. O usuário também observou a indicação de armazenamento indisponível na página; isso corresponde à recusa da consulta, não a disco cheio.

O b11 mantém o lstat nativo quando disponível. Se ele falhar especificamente com EPERM, EACCES ou ENOSYS, inspeciona apenas arquivos comuns e diretórios por `open(O_RDONLY | O_NONBLOCK | O_NOFOLLOW)` seguido de `fstat`. Há uma consulta preliminar de tipo para evitar abrir FIFOs, dispositivos e sockets, mas seu resultado nunca é usado sozinho como substituto de lstat: o descritor sem seguir links é obrigatório e seu tipo é validado novamente. Links internos, externos, para diretórios ou pendentes continuam recusados nessa alternativa. Outros erros da consulta nativa continuam propagados. A [implementação OpenOrbis de fstat](https://github.com/OpenOrbis/musl/blob/master/src/stat/fstat.c) encaminha ao `_fstat` do sistema. A disponibilidade desse caminho com as credenciais originais ainda precisa ser confirmada no PS4.

O diagnóstico de inicialização agora inclui resultados separados da abertura de cada pasta com O_NOFOLLOW e de fstat. Não foram adicionados novos pedidos de credenciais, offsets ou valores antigos de espaço. A consulta de espaço continua pendente de uma solução que preserve a escrita.

O `make test` completo do b11 passou. Inclui o teste específico de descritores para arquivos/diretórios e recusa de links e FIFO, além da API integrada com lstat e readlink simulados como recusados. O download local dessa variante foi verificado byte a byte, com operações de arquivos e confinamento aprovados. Compilação PS4 com `-Werror`, `pkg_validate` e `tests/test_package.py` passaram. O syscall recusado no b10 e a alternativa por descritor foram exercitados em ambientes diferentes: os resultados locais não validam a execução física do b11.

## Primeiro download concluído pela API no PS4: b11

A API confirmou versão 0.1.10/build 11. A listagem de downloads retornou HTTP 200 com a pasta vazia; os diagnósticos de abertura, fstat, resolução e escrita passaram antes da mudança de credenciais e depois da restauração, nas duas threads. A consulta de espaço continuou recusada, sem apresentar medição antiga como atual.

O computador 192.0.2.9 serviu `ps4dm-teste-b11-16MiB.bin`, com 16777216 bytes determinísticos e SHA-256 de origem `01c65c8d6d336a8f1e9acf8bbfe807f7c1d0ec666ff41bc2db9f679849f03c03`. O PS4 solicitou o probe e quatro intervalos contíguos de 4194304 bytes, cobrindo o arquivo inteiro. O servidor registrou o envio integral dos quatro intervalos, cujas requisições se sobrepuseram no tempo. O estado final informou `done`, tamanho e progresso 16777216, quatro conexões aceitas, nenhuma recusada e erro vazio. O histórico também registrou a conclusão; o log registrou o caminho final e a notificação de término. Nenhum erro de persistência da fila apareceu no trecho do teste. O servidor temporário foi encerrado, e o arquivo foi preservado no console. Evidência: `docs/resultados/ps4-b11-download-http.json`.

Contudo, a listagem reportou 32832 bytes e mtime zero. Assim, o estado de conclusão não foi tratado como verificação do tamanho físico nem como comparação dos bytes do arquivo. O hash acima é apenas do arquivo de origem. HTTPS, pausa/retomada e persistência após reiniciar o aplicativo continuam pendentes.

## b12: correção da ABI de struct stat

O `bits/alltypes.h` distribuído com OpenOrbis 0.5.4 contém duas declarações protegidas de mode_t: a primeira de 32 bits impede a posterior de 16 bits. Com essa primeira definição, struct stat tem st_size no offset 80; o [layout FreeBSD 9](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/sys/stat.h) usa mode_t de 16 bits e st_size no offset 72. O deslocamento faz o código ler st_blocks como st_size e a parte de nanossegundos como tempo de modificação, o que corresponde aos valores observados. A confirmação física da correção permanece necessária.

O cabeçalho de compatibilidade `src/orbis_abi.h` é incluído antes dos cabeçalhos SDK no build do gerenciador PS4, fixa mode_t/nlink_t de 16 bits e verifica estaticamente tamanho 120 e offsets de modo, links, mtime e tamanho. Não modifica os arquivos da SDK nem o build de computador. O diagnóstico de escrita agora também compara stat e fstat com o tamanho conhecido de um byte. A verificação de nomes existentes do downloader passa a usar path_lstat, evitando a função lstat não implementada da libc para arquivos comuns já presentes.

O próximo teste deve primeiro conferir o arquivo de 16 MiB já baixado, sem repetir a transferência. A consulta de espaço continua pendente de uma solução compatível com as credenciais que permitem gravar. Não foi adicionado um endpoint de leitura ou hash; a integridade dos bytes no console continua sem verificação independente.

O `make test` completo do b12 passou, incluindo a API com metadados restritos e as verificações de tamanho conhecido. O build PS4 passou nas asserções de ABI e foi compilado com `-Werror`. O PKG passou em `pkg_validate` e `tests/test_package.py`. O resultado da ABI corrigida e a conferência do arquivo baixado ainda dependem da instalação do b12 no console.

## b12 validado no PS4: tamanho, recuperação da fila e operações de arquivos

A API confirmou versão 0.1.11/build 12. Os testes conhecidos de um byte retornaram fstat_size=1 e stat_size=1, sem erros, nas duas pastas e nas threads principal e de teste, antes da mudança de credenciais e depois da restauração. A listagem retornou HTTP 200 e o arquivo baixado anteriormente foi reportado com exatamente 16777216 bytes e mtime 1796514001. Isso confirma no console a correção do deslocamento de struct stat. A fila recuperou a entrada concluída e o histórico preservou seu registro após fechar a versão anterior e abrir o b12; não foi necessário baixar o arquivo novamente. Os contadores transitórios de conexões foram zerados na recuperação; a comprovação das quatro conexões permanece no relatório do b11. Evidência: `docs/resultados/ps4-b12-storage.json`.

Também foram executadas operações reais pela API: criar uma pasta temporária exclusiva, copiar o arquivo de 16 MiB, conferir o tamanho, renomear a cópia, criar uma subpasta, mover a cópia, conferir a nova localização e remover a árvore temporária. Todos os trabalhos concluíram com estado done. A listagem final confirmou a remoção da pasta de teste e a preservação do arquivo original com 16777216 bytes. Não foram excluídos outros arquivos nem encerrado o aplicativo. Evidência: `docs/resultados/ps4-b12-files.json`.

A consulta de espaço continua retornando permission_denied com as credenciais que permitem gravar. A integridade byte a byte ou SHA-256 do arquivo no PS4 ainda não foi verificada; igualdade de tamanho não foi tratada como equivalência de conteúdo. HTTPS e pausa/retomada de uma transferência incompleta continuam pendentes. Não foi gerada nova revisão de código para esses testes.

## b12: pausa/retomada e HTTPS confirmados no console

Um segundo arquivo determinístico de 16777216 bytes, `ps4dm-teste-b12-retomada-16MiB.bin`, foi servido pela rede local com vazão limitada. O download ID 2 foi pausado em 4194304 bytes e permaneceu no mesmo estado e progresso durante dois segundos. A retomada solicitou quatro intervalos a partir de 1048576, 5242880, 9437184 e 13631488, em vez de reiniciar cada segmento. O estado final e a listagem confirmaram 16777216 bytes, quatro conexões aceitas e nenhuma recusa. O servidor temporário foi encerrado, preservando o arquivo no PS4. Evidência: `docs/resultados/ps4-b12-pause-resume.json`. Esse teste não incluiu fechar e reabrir o aplicativo durante uma transferência incompleta.

O download HTTPS ID 3 usou a licença pública do repositório original em uma revisão fixa: `https://raw.githubusercontent.com/jpemendonca/PS5-Download-Manager/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/LICENSE`. Foi salvo como `ps4dm-teste-b12-https-LICENSE.txt`. Tamanho de origem, progresso final e listagem coincidiram em 32458 bytes. O estado final foi done, insecure=false, cert_error=false e erro vazio. A validação de certificados permaneceu ativada. Não foi executado um teste negativo com certificado inválido. Evidência: `docs/resultados/ps4-b12-https.json`.

## SHA-256 dos arquivos do PS4 conferido via FTP

O usuário confirmou o FTP GoldHEN ativo na porta 2121. Foram usadas somente conexão/autenticação anônima, modo binário e RETR dos três caminhos conhecidos de teste sob `/data/ps4dm/downloads`, sem modificar arquivos. A contagem de bytes e o SHA-256 de cada fluxo lido do console coincidiram integralmente com os arquivos de origem:

| Arquivo | Bytes | SHA-256 |
| --- | ---: | --- |
| ps4dm-teste-b11-16MiB.bin | 16777216 | 01c65c8d6d336a8f1e9acf8bbfe807f7c1d0ec666ff41bc2db9f679849f03c03 |
| ps4dm-teste-b12-retomada-16MiB.bin | 16777216 | 15a1f2b36d36782b21bc98dc4475c673927f2ac135fa6701ed137fccb4531e3a |
| ps4dm-teste-b12-https-LICENSE.txt | 32458 | 3984580d3f23156e3e30e1df6ad47e40a48351d5c727bda7a6c5bbc55dccabf5 |

Portanto, a integridade do download paralelo HTTP, do arquivo pausado/retomado e do arquivo HTTPS está confirmada nesses testes físicos. Evidência: `docs/resultados/ps4-b12-sha256-ftp.json`. O FTP foi usado apenas como canal independente de conferência e não como dependência do downloader. Não houve alteração de código ou nova versão de PKG nesta rodada.

A consulta de espaço livre continua recusada. Recuperação de uma transferência incompleta após reabrir, unidades USB, extração, instalação de outros PKGs, interface dentro do console e comportamento em segundo plano ainda precisam de implementação ou validação, conforme o estágio documentado de cada recurso.

## b13: contexto GoldHEN com usuário efetivo original

Os resultados b9–b12 demonstram perda de escrita após o GoldHEN trocar o uid efetivo original 1 por 0, com recuperação após restaurar todo o backup. Isso não identifica por si só qual campo do contexto concede a consulta de espaço. O b13 testa uma alternativa pública e portátil: após detectar perda da escrita, chama o syscall Orbis seteuid (183) com o cr_uid salvo, verifica o uid efetivo pelo syscall 25 e repete a criação/leitura/metadados/limpeza nas duas pastas e contextos. O backup GoldHEN não é modificado. Se a chamada falhar, o uid não coincidir ou qualquer teste de escrita falhar, solicita a restauração completa, como no b12. Não altera os modos 0755/0700 das pastas e não usa offsets.

A [implementação FreeBSD de seteuid](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/kern/kern_prot.c) altera o usuário efetivo por uma cópia de credenciais. O [caminho fstatfs](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/kern/vfs_syscalls.c) também envolve controles de contexto/montagem. Essas referências fundamentam a hipótese, mas não comprovam que a implementação do PS4 permitirá simultaneamente escrita e consulta de espaço: isso continua pendente do teste físico b13.

Os testes simulados verificam uid esperado, recusa de seteuid, retorno com uid incorreto, idempotência, preservação do backup, restauração e rejeição de uma seleção aparentemente bem-sucedida quando a escrita ainda falha. O `make test` completo passou, incluindo API normal e com metadados restritos. O PS4 compilou com as asserções de ABI e -Werror; pkg_validate e tests/test_package.py passaram.

## Preparação da retomada entre versões

Foi criado no b12 o download ID 4, `ps4dm-teste-reabertura-16MiB.bin`, com 16777216 bytes e SHA-256 de origem b6d8ced11063b949bc4b250e7a8345aede449434899172e95843a1c3ad0828e4. A pausa ficou estável em 4194304 bytes. A leitura FTP do `.part.json` confirmou quatro segmentos, cada um com 1048576 bytes gravados, e o ETag do servidor controlado. O FTP recusou a leitura de queue.json dentro da pasta de estado protegida (550); nenhuma permissão foi alterada para contornar essa recusa. Evidência estática: `docs/resultados/ps4-restart-saved.json`. A origem temporária continua disponível para retomar após reabrir; a persistência completa e o hash final ainda dependem dessa etapa.

A pausa do ID 4 foi reconfirmada e `/api/exit` retornou ok. A consulta posterior de estado deixou de conectar, confirmando o encerramento do serviço para a troca de versão. Evidência: `docs/resultados/ps4-restart-shutdown.json`. A reabertura pelo usuário ainda é necessária para completar o teste.

## b13 no PS4: espaço e escrita simultâneos

A API confirmou versão 0.1.12/build 13. O log mostrou seleção do uid efetivo original 1, mantendo uid real 0 no contexto GoldHEN. As verificações de escrita, tamanho conhecido, abertura, metadados e resolução passaram nas duas pastas e threads depois dessa seleção. A API de raízes retornou espaço e capacidade válidos, sem space_error: 387790200832 bytes livres de 444006027264 antes da retomada. Depois de gravar os segmentos restantes, a medição retornou 387777622016 bytes livres. Trata-se de nova medição do sistema, sem cache ou estimativa. Evidência: `docs/resultados/ps4-b13-storage.json` e `docs/resultados/ps4-b13-restart.json`.

## Retomada após fechar/reabrir concluída no b13

O ID 4 foi recuperado em estado paused com exatamente 4194304 bytes gravados. A retomada requisitou somente os intervalos 1048576–4194303, 5242880–8388607, 9437184–12582911 e 13631488–16777215, totalizando 12582912 bytes restantes. A API e a listagem confirmaram conclusão e tamanho final 16777216. A leitura FTP conferiu SHA-256 `b6d8ced11063b949bc4b250e7a8345aede449434899172e95843a1c3ad0828e4`, idêntico à origem. O servidor temporário foi encerrado após a conferência. Evidências: `docs/resultados/ps4-b13-restart.json` e o registro de requisições em `docs/resultados/ps4-restart-prepared.json`.

No mesmo contexto b13, criação de pasta, cópia de 16 MiB, renomeação, movimentação e exclusão da árvore temporária passaram novamente; o original foi preservado. Evidência: `docs/resultados/ps4-b13-files.json`.

## Regressão HTTPS b13 e preparação b14

A repetição da mesma licença pública do GitHub no b13 falhou antes de gravar, com cert_error=true e `certificate not trusted (ssl 0x8095f00a, detail 0x20)`, mantendo insecure=false. O ID 5 foi preservado na fila para repetir o teste. A enumeração de CAs no início do b13 retornou -1, apesar de a carga PEM reportar sucesso. O HTTPS havia passado e seu hash fora conferido no b12, com credenciais totalmente restauradas. Evidência: `docs/resultados/ps4-b13-https.json`. A regressão foi registrada; não se considerou o HTTPS validado nesse novo contexto.

O b14 move http_init para antes de storage_prepare, de modo que a biblioteca de rede e a carga de certificados sejam inicializadas com as credenciais originais. Nenhum trabalhador de download é iniciado até terminar essa seleção. O contexto de armazenamento do b13 é mantido; também há um diagnóstico de enumeração de CAs após selecioná-lo. Nenhuma verificação de certificados foi desativada nem erro TLS convertido em sucesso. O efeito real dessa ordem no PS4 ainda depende de teste físico.

O encerramento normal do b13 retornou ok. A leitura posterior do log via FTP confirmou `permissions: original credentials restored` e `main: queue saved, stopped`, validando a restauração completa após o uso de seteuid. Evidência: `docs/resultados/ps4-b13-shutdown.json`.

O `make test` completo do b14 passou, incluindo API normal e com consultas de metadados recusadas. A compilação PS4 com -Werror e asserções de ABI, pkg_validate e tests/test_package.py passaram. Esses testes locais não validam TLS do console: o HTTPS do b14 permanece pendente da instalação e repetição física.

## Resultado b14: espaço mantido, HTTPS ainda recusado

O console confirmou versão 0.1.13/build 14, espaço disponível 387777601536 bytes de 444006027264, sem erro de consulta, e listagem normal. O diagnóstico de um byte e as verificações de escrita/metadados passaram. A inicialização TLS antes das permissões enumerou 47 CAs do sistema e 168 após carregar as raízes. Depois de selecionar o contexto de armazenamento, a enumeração retornou -1. A repetição do ID 5 continuou falhando com `certificate not trusted (ssl 0x8095f00a, detail 0x20)`, inseguro desativado e zero bytes gravados. A alteração de ordem não resolveu o HTTPS. Evidências: `docs/resultados/ps4-b14-storage.json` e `docs/resultados/ps4-b14-https.json`.

## Preparação b15: IDs reais e efetivos originais

O b13/b14 restaura somente o usuário efetivo, deixando no log uid real 0 e efetivo 1. O b15 troca essa seleção por setregid (syscall Orbis 127) e setreuid (126), com os IDs guardados no backup original. A ordem aplica os grupos antes de trocar os usuários. Os quatro valores são conferidos por getuid/geteuid/getgid/getegid; qualquer recusa ou divergência retorna ao caminho de restauração completa. O backup não é modificado, e os testes reais de escrita continuam obrigatórios. Não são alterados auth IDs/capacidades via offsets nem são desativadas verificações TLS. Essa é uma hipótese sobre o contexto exigido pela biblioteca de certificados; seu efeito ainda precisa ser testado no console.

A enumeração de CAs agora registra o retorno hexadecimal de sceHttpsGetCaList em caso de falha, em vez de apenas o marcador -1. Os testes simulados usam valores diferentes para os quatro IDs, verificam recusa na troca de grupos e usuários, divergência em cada uma das quatro consultas, idempotência e preservação do backup para restauração. Não foi tentada a transferência com insecure=true.

O make test completo do b15 passou, assim como o build PS4 com -Werror e asserções de ABI, pkg_validate e tests/test_package.py. O resultado físico dos IDs restaurados e do HTTPS permanece pendente.

O b14 foi encerrado pelo endpoint próprio. A leitura posterior do log confirmou restauração das credenciais originais e fila salva/serviço parado. A primeira leitura ocorreu antes do término; a consulta posterior confirmou a conclusão. Evidência: docs/resultados/ps4-b14-shutdown.json.

## Resultado físico b15: quatro IDs corretos, TLS ainda falha

A API confirmou versão 0.1.14/build 15. O log mostrou ruid=1/euid=1/rgid=1/egid=1 no contexto GoldHEN, e os testes de escrita e metadados passaram nas duas pastas e threads. A consulta de espaço retornou 387777581056 bytes disponíveis, capacidade 444006027264 e space_error=null. A listagem continuou correta. A consulta de CAs retornou o erro exato 0x80020002, definido como ORBIS_KERNEL_ERROR_ENOENT na SDK pública. A repetição HTTPS ID 5 manteve insecure=false, falhou com cert_error=true e detalhe 0x20 e não gravou bytes. Evidências: `docs/resultados/ps4-b15-storage.json` e `docs/resultados/ps4-b15-https.json`. Restaurar os IDs POSIX não resolveu a regressão TLS.

## Preparação b16: preservar a visão de arquivos do aplicativo

A nova hipótese é que a biblioteca procura um caminho que deixa de existir na visão global de arquivos selecionada pela concessão GoldHEN. ENOENT demonstra uma falha de localização, mas não identifica o caminho exato nem prova sozinho essa hipótese. O b16 abre a raiz original `/` como diretório sem seguir links, verifica seu tipo e mantém o descritor antes de pedir permissões. Quando precisa selecionar a identidade original, primeiro usa fchdir (13) e chroot (61) a partir desse descritor e depois os IDs públicos do b15. Essas operações afetam somente a visão de arquivos desse processo; não são criados links, pastas ou montagens globais para atender à biblioteca. O backup oficial GoldHEN permanece intacto para restauração.

Se não conseguir preservar a raiz antes da concessão, continua sem conceder permissões extras. Se falhar ao reentrar na visão, trocar IDs ou verificar a escrita, usa a restauração completa existente. O descritor é fechado em recusa da concessão ou depois da restauração bem-sucedida; permanece disponível quando a restauração falha para permitir uma nova tentativa. O diagnóstico passa a registrar stat de `/app0` e `/common` antes e depois de cada contexto. A validação de certificados permanece ativada.

Os testes simulados verificam abertura/tipo da raiz, falha de fchdir e chroot, recusa das trocas de IDs, idempotência, integridade do backup e fechamento do descritor. Não executam chroot no computador: as chamadas Orbis são simuladas. A disponibilidade desses caminhos e sua relação com TLS no PS4 continuam pendentes de confirmação física.

O make test completo do b16 passou, incluindo as variantes da API e os testes de permissões. O build PS4 passou com -Werror e asserções de ABI; pkg_validate e tests/test_package.py também passaram. A visão de arquivos e o HTTPS do b16 ainda não foram validados no console.

## Resultado físico b16: chroot recusado, fallback TLS íntegro

A API confirmou versão 0.1.15/build 16. Fchdir não registrou falha, mas chroot retornou -1/errno=1; o programa restaurou integralmente as credenciais originais. A escrita e a resolução passaram após restaurar, e a enumeração de CAs voltou a 168. A consulta de espaço voltou a permission_denied. `/app0` existia antes da concessão e após restaurar, mas não no contexto concedido; `/common` não existia em nenhuma etapa. Assim, a alteração de visão foi observada para app0, mas o caminho ausente usado pela biblioteca TLS não foi identificado. Evidência: `docs/resultados/ps4-b16-storage.json`.

No fallback original do b16, o ID 5 concluiu o HTTPS com insecure=false, cert_error=false e 32458 bytes. A leitura FTP confirmou SHA-256 `3984580d3f23156e3e30e1df6ad47e40a48351d5c727bda7a6c5bbc55dccabf5`. Isso recupera o HTTPS com integridade, sem solucionar a consulta de espaço nesse contexto. Evidência: `docs/resultados/ps4-b16-https.json`.

## Preparação b17: seleção limitada por três verificações

O b17 abandona chroot e as trocas POSIX separadas. Preserva o backup original e captura, por uma segunda chamada de jailbreak da própria SDK, o contexto já concedido. Monta quadros candidatos a partir dessas duas cópias, mantendo sempre os IDs POSIX e fd_cdir/fd_jdir/fd_rdir originais. Os bits do índice selecionam capacidades (bit 0), autoridade (bit 1) e prison (bit 2) do backup concedido, resultando em até oito combinações; a configuração zero é a original. Esses perfis são montados pelo projeto, não um novo recurso documentado da SDK. A aplicação usa o comando oficial de restauração e somente valores capturados pela própria SDK; não há leitura/escrita por offsets ou endereços adivinhados. O backup original permanece intacto para o encerramento e para qualquer recusa.

A escolha acontece antes de iniciar os trabalhadores do aplicativo. Em cada perfil, exige escrita e metadados corretos nas duas pastas e threads, fs_free_bytes não negativo e enumeração de CAs positiva. Zero bytes livres é uma consulta válida, não um erro de medição. A primeira configuração que passa é mantida. Uma recusa de aplicação interrompe a seleção; se nenhuma passar, restaura todo o backup original. O teste de CAs é local e não exige internet na inicialização, mas não substitui um handshake e hash reais após a seleção.

Os testes simulados verificam os oito quadros, preservação dos IDs e diretórios, snapshot original imutável, captura concedida única, captura incompleta/recusada, aplicação recusada, idempotência, nova tentativa de restauração e ciclo de vida do descritor original. A seleção de armazenamento verifica os três requisitos juntos, falha isolada em espaço/CAs/escrita, fallback, recusa de restauração, SDK indisponível e limpeza dos arquivos temporários. Nenhum desses testes aplica quadros ou mudanças de root no computador: a API Orbis é simulada.

O make test completo final do b17 passou com as oito combinações, além das variantes da API e dos testes de caminhos restritos. O build PS4 com -Werror e asserções de ABI, pkg_validate e tests/test_package.py passaram. O b16 foi encerrado pelo endpoint próprio, com fila salva e serviço parado; suas credenciais já haviam sido restauradas pelo fallback de inicialização. Evidência: docs/resultados/ps4-b16-shutdown.json. A seleção real de um perfil b17 e a transferência HTTPS nesse perfil ainda estão pendentes de instalação no PS4.

## b17 validado: escrita, espaço e HTTPS simultâneos

A API confirmou versão 0.1.16/build 17. O perfil zero, totalmente original, passou em escrita e enumeração de 168 CAs, mas fs_free_bytes retornou -1. O perfil 1 preservou os diretórios, os IDs POSIX, o prison e a autoridade originais, alterando somente o vetor de capacidades para o capturado do GoldHEN. Nesse perfil, escrita e metadados passaram nas duas pastas e threads, a consulta informou 387777511424 bytes livres de 444006027264, e a enumeração manteve 168 CAs. O seletor aceitou esse perfil; os perfis seguintes não foram aplicados. Não há cache ou estimativa de espaço. Evidência: `docs/resultados/ps4-b17-storage.json`.

O novo download HTTPS ID 6, `ps4dm-teste-b17-https-LICENSE.txt`, concluiu com 32458 bytes, insecure=false, cert_error=false e erro vazio. A listagem e a leitura independente por FTP confirmaram tamanho e SHA-256 `3984580d3f23156e3e30e1df6ad47e40a48351d5c727bda7a6c5bbc55dccabf5`, idêntico à origem. A consulta de espaço permaneceu válida após gravar. Evidência: `docs/resultados/ps4-b17-https.json`.

Criação de pasta, cópia de 16 MiB, renomeação, movimentação e exclusão da árvore temporária passaram no mesmo perfil, preservando o original. Evidência: `docs/resultados/ps4-b17-files.json`.

## Verificação negativa de certificados e continuidade do HTTPS

Foi usado o endpoint público `https://self-signed.badssl.com/`, listado no [projeto de testes BadSSL](https://github.com/chromium/badssl.com/blob/master/README.md). O ID 7 falhou conforme esperado com cert_error=true, insecure=false e zero bytes gravados. A entrada criada exclusivamente para essa verificação foi removida da fila e do histórico, sem alterar outros registros. A validação de certificados não foi desativada. Evidência: `docs/resultados/ps4-b17-invalid-certificate.json`.

Como a biblioteca tenta também carregar as raízes em DER em uma falha de confiança, foi executado outro HTTPS válido depois da recusa. O ID 8 concluiu com 32458 bytes e hash correto. O nome pedido já existia; o downloader escolheu `ps4dm-teste-b17-https-LICENSE (1).txt`. A leitura FTP dos dois arquivos confirmou conteúdo integral e original preservado. A consulta de espaço continuou válida. Evidência: `docs/resultados/ps4-b17-https-after-invalid.json`.

A conferência final encontrou todos os sete downloads restantes concluídos, listagem acessível e consulta de espaço sem erro. O aplicativo foi deixado aberto, sem gerar outro build. Evidência: `docs/resultados/ps4-b17-final.json`. Os problemas de armazenamento e TLS tratados nesta etapa estão resolvidos nesses testes físicos. Isso não valida USB, extração, instalação de outros PKGs, interface nativa ou execução em segundo plano, que permanecem no roteiro de desenvolvimento.

## B18: identidade visual e acesso web

A prévia da tela Início foi aprovada e as imagens enviadas pelo usuário foram aplicadas à página/ícone. O usuário confirmou instalação e acesso por computador/smartphone, mas a TV ficou preta. O b18 ainda não inicializava um renderizador. Essa implementação visual web não foi apresentada como prova de interface na TV. [Registro b18](versoes/b18.md).

## B19: navegação física confirmada e publicação autorizada

Em 7 de dezembro de 2026, o usuário informou que conseguiu navegar no PS4 e autorizou a atualização do GitHub. Relatou imagem um pouco pixelada e adiou seu refinamento. A consulta de diagnóstico confirmou 0.1.18/build19/plataforma ps4, interface disponível e erros de vídeo/controle iguais a zero; o relato físico do usuário é a confirmação da TV, não o contador de quadros. [Aprovação e alcance dos testes](versoes/b19.md).

O próximo passo solicitado é armazenamento externo. O usuário especificou HD configurado como armazenamento estendido do PS4. Essa etapa não está incluída como concluída ou aprovada no b19.


## Consolidação b20–b23 e aprovação — 8/12/2026

Os registros [b20](versoes/b20.md), [b21](versoes/b21.md), [b22](versoes/b22.md) e [b23](versoes/b23.md) preservam as tentativas de acesso ao armazenamento estendido. b20 falhou em ENOENT; b21 preservou /mnt mas a operação relativa retornou EINVAL; b22 não resolveu com chamada nativa/compatibilidade de flag. No b23 a captura absoluta inicial do HD e os contadores funcionaram, confirmados pelo usuário e pela API. Controle interno também retornou EINVAL na abertura relativa. A causa exata não foi comprovada.

O usuário confirmou HD 1/capacidade e a mensagem de escrita ainda não validada. Informou que não possui um segundo HD: o cartão HD 2 é posição fixa de sondagem, com classificação inadequada da ausência. Em 8/12/2026 autorizou a atualização do Git e a continuação. Esta publicação registra o estado parcial b23; escrita/downloads externos e alterações posteriores continuam pendentes.


## B24–b27 e aprovação em11/12/2026

O [b24](versoes/b24.md) distinguiu HD ausente e absoluto/relativo; [b25](versoes/b25.md) falhou em save_cwd22; [b26](versoes/b26.md) não continuou a criação após transferir o contêiner privado ao UID1. No [b27](versoes/b27.md), o proprietário criou downloads e completou o arquivo de teste com leitura/comparação e limpeza, seguido de restauração e perfil1/168CAs. Usuário autorizou publicação do avanço e solicitou prosseguir com escrita em execução e download real. Essa etapa futura não é considerada validada pelo bootstrap.


## B28: HTTP externo e controle HTTPS interno —11/12/2026

O usuário instalou/acionou a prova e autorizou os testes. O agente repetiu escrita em uso, transferiu16MiB para o arquivo reservado no HD e comparou a cópia exportada ao manifesto: SHA-256 idêntico. Repetir a prova não alterou o concluído. Controle HTTPS interno35149 bytes, insecure=false, concluiu e teve hash conferido por FTP. Servidor de origem encerrado. Depois o usuário aprovou a atualização b28 e solicitou fila normal sem teto experimental. Não registrar essa próxima etapa como validada. [Registro](versoes/b28.md).
