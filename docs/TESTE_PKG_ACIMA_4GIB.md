# Teste de instalação de PKG acima de4GiB — validação física local

**Estado vigente13/12/2026:** fixture própria CRML00004/1.00 acima de4GiB instalada pelo controle, app.pkg/hash conferidos, abertura/notificação confirmadas pelo usuário e origem/instalado integralmente preservados após reabrir. Todas14 linhas da fila idênticas. Resultado validado nesse alcance e publicação aprovada pelo usuário em13/12/2026. As seções seguintes preservam a preparação, falhas e recuperação anteriores.

12/12/2026. Planejado e preparado localmente após validação/publicação da instalação própria514,9MiB no b43. Código do gerenciador e Release b43 mantidos. Nenhuma publicação deste novo ensaio autorizada. Download não comprova instalação ou abertura.

## Fixture própria e alcance

Caramelo - Teste PKG 5 GiB, CRML00004/1.00, CONTENT_ID IV0000-CRML00004_00-CARAMELO5GIB0001. PKG5375524864bytes, SHA256ed1a9982df7ea8e80a41f409938b46643c90664534bbd8a9b5b411675e197fc0, inclui5368709120bytes de dados neutros. Executável mínimo só pede notificação e aguarda; não abre os dados neutros, arquivos ou rede. Não é título comercial, patch, DLC nem substituição. Novo TITLE_ID evita reutilizar o teste CRML00003. Limpeza específica L2 do b43 é restrita ao CRML00003, portanto não se aplica ao CRML00004.

Tarefa21 e seu homebrew instalado devem permanecer preservados. Há13 tarefas anteriores ao novo ensaio. Interno tinha387080015872bytes livres; HD estendido307225419776bytes livres na consulta inicial. Valores são evidências daquele momento, não reserva ou promessa de espaço. A origem nova usa a pasta interna gerenciada; o sistema escolhe o destino da instalação. Este ensaio isola o caminho de instalação acima de4GiB; download no HD já foi testado com5GiB anteriormente.

## Falha local e preparação do empacotador

O PkgTool do SDK recusou a fixture com erro Playgo Chunk hash file was not allocated enough space antes de gerar PKG válido. Estrutura SELF/ELF já havia passado; nenhum arquivo inválido foi enviado ao PS4. O código upstream usa uma estimativa da tabela PlayGo antes do tamanho final alinhado. Foi recompilado localmente o fonte público LibOrbisPkg commit643477263b2644e0803e0f58b8726ea4e3f3b7d4, LGPL-3.0, com reserva iterativa que considera a tabela de metadados e os próprios hashes. Patch em tools/patches/liborbispkg-playgo-reservation.patch. Isso é um ajuste no empacotador do computador, não no gerenciador PS4.

Compilação isolada em /tmp, SDK .NET8.0.428 oficial com SHA-512 conferido. Apenas Core csproj retargetados para net8.0; toolkit original não foi sobrescrito. Há avisos de APIs criptográficas obsoletas no fonte upstream, sem erro de compilação. O sandbox recusou o mutex inicial do .NET; a compilação foi executada com acesso local ao mecanismo de IPC. Não foi uma falha no console.

A fixture resultante foi verificada pelo pkg_validate original do SDK, sem ERROR, e pelo parser real header/PARAM_SFO do projeto. Tamanho físico corresponde ao campo de64bits no cabeçalho, supera4294967295 e tem hash integral local. Não equivale a autenticação criptográfica do conteúdo pelo analisador do Caramelo. Fonte correspondente da fixture está no ZIP local, com patch e atribuições; nenhum binário proprietário ou PKG de terceiro foi introduzido.

Referências: [código do empacotador](https://github.com/maxton/LibOrbisPkg/blob/643477263b2644e0803e0f58b8726ea4e3f3b7d4/LibOrbisPkg/PKG/PkgBuilder.cs), [relato upstream64](https://github.com/maxton/LibOrbisPkg/issues/64). O sintoma é compatível com a limitação conhecida; não afirmar identidade de revisão entre o binário original do SDK e esse fonte sem prova.

## Envio e roteiro

Servidor temporário publica apenas a fixture, sem listagem, restrito aos clientes da rede de teste. HEAD, tamanho, Range acima de4GiB e últimos bytes comparados ao arquivo local antes de adicionar uma única tarefa22 ao Caramelo. Quatro conexões; demais13 tarefas preservadas. Conferir término, tamanho, SHA-256 integral no PS4 e metadados antes de pedir instalação.

1. Com b43 aberto, selecionar em Downloads a nova tarefa22/Caramelo-Teste-PKG-5GiB-1.00.pkg quando concluída e com integridade conferida.
2. X abre instalação; conferir CRML00004/1.00 e tamanho acima de4GiB, Quadrado marca consentimento, direita escolhe instalar e X confirma. Não usar L2, que pertence à remoção do teste anteriorCRML00003.
3. Manter Caramelo aberto e aguardar sem cancelar. Conferir tarefa própria BGFT, bytes acima do limite de32bits até o total, erros e nova consulta do sistema. Título previamente registrado continua recusado; não contornar a guarda.
4. Conferir app.pkg instalado/tamanho/hash. Só então abrir o novo teste e confirmar notificação com o usuário; reabrir Caramelo e conferir preservação da origem, instalado e13 tarefas anteriores.
5. Não apagar tarefa21, seu arquivo ou aplicativo. Não limpar a nova origem nem o novo aplicativo até orientação específica. Remoção genérica pelo controle não está implementada; se necessário, apenas o usuário poderá remover o novo teste pelo menu do PS4 dentro de um procedimento posterior.

Estados: preparação/compilação/validação do computador concluídas; download22 em andamento no início deste registro; instalação real, abertura, reabertura e aprovação/publicação deste novo ensaio pendentes.


## Origem22 pronta no PS4

Transferência completou5375524864bytes com quatro conexões. Leitura FTP integral conferiu SHA256ed1a9982df7ea8e80a41f409938b46643c90664534bbd8a9b5b411675e197fc0, idêntico ao arquivo local. Parser do console reconheceu CRML00004/1.00, categoria gd/base e tamanho acima de4GiB. Instalador permanece idle/busy=false; todas13 tarefas anteriores idênticas, incluindo origem21. Servidor temporário encerrado após a confirmação do hash.

Agora aguarda confirmação de instalação pelo controle; nenhuma instalação de CRML00004 foi iniciada pelo agente. Compilação, validação do computador e download/hash não são execução confirmada do novo teste. Gerenciador b43/Release existentes mantidos; ajustes do empacotador/fixture e evidências novas continuam locais até teste e aprovação. [Evidência](resultados/ps4-preparacao-pkg-acima4gib.json).


## Conferência13/12/2026 — instalação ainda não confirmada

Usuário informou instalação terminada. API está idle em uma nova abertura, sem tarefa de instalação/progresso preservados. Fonte22 continua done5375524864bytes/metadados CRML00004/1.00;13 tarefas anteriores idênticas. Na linha22 apenas média, ranges e accepted voltaram aos padrões de reabertura, sem mudança do arquivo/tamanho/estado. Nenhum evento de revisão/confirmação22 ou CRML00004 encontrado nos logs atual e rotacionado capturados. HD ext0 presente/montado; app.pkg de CRML00004 não pôde ser lido nos caminhos conhecidos interno/ext0/ext1, e listagem de ext0/user/app contém apenas o testeCRML00003 entre os nossos títulos.

Isso ainda não prova falha nem ausência de registro no sistema: não houve nova AppExists de CRML00004. Solicitar esclarecimento sobre confirmação explícita de instalação versus conclusão do download/ícone no menu antes de repetir operação. Nenhuma instalação/cancelamento/limpeza executada pelo agente, sem publicação. [Registro local](resultados/ps4-tarefa22-instalacao-nao-confirmada.json).


## Conferência seguinte — ação observada diferente do teste esperado

Usuário esclareceu primeiro que apenas o download havia concluído e depois relatou confirmação da instalação22. Nova captura, entretanto, confirmou tarefa BGFT268435704 do download21/CRML00003,539885568bytes, system_reported/100% e consulta após transferência0/presente. Nos logs21:13:19–21:13:30, a tarefa22 foi revisada no painel native-cleanup, recebeu consentimento e confirmação de exclusão; unlink interno terminou e a linha/arquivo foram removidos. Após reabrir,21:14:07–21:14:32, foi revisado/confirmado o pacote21 e instalado CRML00003. Horários são os do console.

Assim, não houve confirmação da instalação do CRML00004 acima de4GiB. Não atribuir falha ao instalador nem erro de64bits: a ação registrada foi exclusão22 seguida de instalação21. As13 linhas anteriores ao download22 continuam idênticas. App.pkg de CRML00003 está no HD com539885568bytes; CRML00004 não está nos caminhos conhecidos, sem nova consulta AppExists4. [Evidência local](resultados/ps4-tarefa22-excluida-tarefa21-instalada.json).

Iniciada restauração da mesma fixture própria, sem recompilar ou alterar o gerenciador, para nova tarefa23 com nome Caramelo-Teste-PKG-5GiB-CRML00004.pkg. Origem21 preservada. Depois de concluir transferência/hash, será necessário fechar/reabrir o Caramelo para liberar a próxima tentativa de instalação; a tentativa21 já ocorreu nesta abertura. **X na fila abre revisão de instalação; Quadrado na fila abre exclusão. Somente dentro da revisão de instalação o Quadrado marca consentimento.** Conferir o título da janela e CRML00004 antes de confirmar. Sem publicação desta etapa.


## Restauração23 concluída e conferida

Nova tarefa23/Caramelo-Teste-PKG-5GiB-CRML00004.pkg terminou5375524864bytes com quatro conexões; SHA-256 integral no PS4ed1a9982df7ea8e80a41f409938b46643c90664534bbd8a9b5b411675e197fc0 igual ao original. Metadados CRML00004/1.00 conferidos. As13 tarefas anteriores preservadas, incluindo21; servidor temporário encerrado. Instalador ainda contém a tentativa concluída21/CRML00003, por isso deve fechar/reabrir antes de confirmar23. Nenhuma instalação do novo teste foi iniciada. [Evidência local](resultados/ps4-tarefa23-restaurada-integridade-confirmada.json).

Orientação de foco: na aba Downloads, seta para baixo entra na lista; selecionar o arquivo5GiB e pressionar X abre a revisão. Aguardar e conferir o cabeçalho Conferir pacote para instalar e TITLE_ID CRML00004 antes de marcar Quadrado. Quadrado na própria fila abre exclusão, não instalação; nesse painel, O volta sem apagar. Não atribuir a confusão observada a essa regra de foco como causa comprovada sem relato do usuário.


## Instalação23 confirmada13/12/2026 — abertura pendente

Usuário confirmou revisão de instalação de CRML00004/1.00 pelo controle. API system_reported/busy=false, própria tarefa268435706,5375524864 de5375524864bytes, preparação/cópia100%, sem erro. Logs: confirmação23 aceita21:26:38.900, consulta antes0/ausente, registro próprio, respostas HTTP206 em offsets acima de4294967295 até5375524863 e consulta final21:30:41.348 retornou0/presente; término de AppInst/BGFT0. Horários são os do console.

App.pkg instalado em /mnt/ext0/user/app/CRML00004/app.pkg foi lido integralmente por FTP:5375524864bytes e SHA256ed1a9982df7ea8e80a41f409938b46643c90664534bbd8a9b5b411675e197fc0, idêntico ao original e à origem23 verificada após baixar. Após instalar, o parser do console reconfirmou origem23 com mesmo tamanho/título/versão; hash integral da origem não foi repetido nesta consulta. Fonte23 continua done sem exclusão pendente;13 tarefas anteriores idênticas. Na própria23, só média/accepted/ranges voltaram aos padrões ao reabrir; não confundir esses campos voláteis com perda do download. Vídeo/controle sem erros.

FTP SIZE informou1080557568 tanto para a origem quanto para o instalado, valor igual a5375524864 módulo4294967296. A contagem real da leitura completa e o SHA comprovam que o instalado não tem esse tamanho menor; não registrar truncamento do arquivo com base no SIZE. O padrão é compatível com limitação no relatório de tamanho; causa específica do servidor FTP não comprovada e sem alteração do servidor por este projeto.

Transferência, registro do sistema e integridade do instalado acima de4GiB confirmados nesta abertura. Falta abrir o novo homebrew e confirmar sua notificação, depois reabrir Caramelo e conferir preservação. Nenhuma limpeza de origens21/23 ou desinstalação realizada pelo agente; nenhum resultado desta etapa publicado. [Evidência local](resultados/ps4-tarefa23-instalacao-acima4gib-confirmada.json).


## Abertura e reabertura confirmadas13/12/2026

Usuário confirmou abertura do Caramelo - Teste PKG 5 GiB e notificação, depois reabriu o gerenciador com o mesmo HD. API confirmou b43/0.1.42, instalador idle/busy=false e vídeo/controle sem erros. Todas14 linhas da fila idênticas à captura após instalar, incluindo23 e as13 anteriores. Desde o último início21:36:24.207 não há nova confirmação de instalação, registro de tarefa ou confirmação de limpeza nos logs capturados.

Após reabrir, instalado no HD e origem23 interna foram lidos integralmente por FTP. Cada um tem5375524864bytes e SHA256ed1a9982df7ea8e80a41f409938b46643c90664534bbd8a9b5b411675e197fc0, igual ao original. Leitura por fluxo e contagem real usadas, sem depender do SIZE do FTP que reportou valor módulo32bits na conferência anterior. Nenhuma nova AppExists de CRML00004 após reabrir; não inferir consulta recente de campos padrão.

Ciclo desta fixture própria acima de4GiB validado: confirmação pelo controle, transferência completa, consulta do sistema, arquivo instalado/hash, abertura/notificação e preservação após reabrir. Não implica instalação de qualquer jogo comercial, patch/DLC/substituição, todos os volumes ou tolerância a energia/remoção a quente. Sem limpeza de23/21 ou seus aplicativos. Código do gerenciador b43 e Release mantidos; helper de fixture/patch de empacotador e resultados novos continuam locais até aprovação explícita. [Evidência consolidada](resultados/ps4-tarefa23-abertura-reabertura-acima4gib.json).

| Etapa | Estado atual |
| --- | --- |
| Planejado | Ensaio próprio acima de4GiB |
| Implementado localmente | FixtureCRML00004, modo de build e correção isolada do empacotador |
| Testado no computador | SELF/layout, validador original, parser, hash e Range acima de4GiB |
| Validado no console | Transferência/instalação/tamanho/hash e preservação após reabrir |
| Testado pelo usuário | Revisão/confirmação no controle, abertura/notificação e reabertura |
| Aprovado para publicação | Pendente para esta etapa |
| Publicado | Não; Release anterior b43 permanece sem mudanças |


## Aprovação de publicação13/12/2026

Usuário autorizou expressamente: “Codex, pode atualizar o nosso GitHub com a instalação acima de 4 GiB da tarefa 23, incluindo abertura, notificação e preservação após reabrir! Depois vamos para o próximo passo recomendado.” A publicação inclui este ciclo próprio acima de4GiB, o fonte correspondente da fixture, patch/atribuição LGPL-3.0 do empacotador e evidências históricas até a preservação final. Flags antigas de aprovação falsa registram a fase da captura e são superadas por esta autorização. O PKG de5GiB da fixture não é adicionado ao histórico Git; o gerenciador b43 e sua Release permanecem os já testados. Nenhuma limpeza das origens21/23 foi autorizada. Próximas mudanças de interface ainda exigem teste e aprovação específicos.
