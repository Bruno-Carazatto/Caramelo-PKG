# Histórico de mudanças

## 0.1.55/b56 — aprovado para Git em18/12/2026, sem Release

- Build explícito de fixture de subpastas próprias,com marcador,criação exclusiva,readback exato e GET de status;versão normal sem flag não cria. Navegação continua somente leitura.
- Usuário testou subpastas/detalhes/pasta vazia/O preservando seleção no interno/HD1. Reabertura:4 arquivos comparados por raiz,0 arquivos/diretórios criados;2 fontes/16 linhas/inventário/14 vínculos preservados.
- FTP não leu as raízes privadas(550);readback é confirmação do helper,sem hash FTP/trace independente.9 auxiliares vazios novos no HD1 separados das fixtures. [B56](docs/versoes/b56.md). Sem Release/upload de PKG.

## 0.1.54/b55 — aprovado para Git em18/12/2026, sem Release

- Captura ampliada a2048 nós/8192 examinados/4000ms cooperativos por raiz,grupos de fila/padrões auxiliares/outros/ambíguos e detalhes com ID da tarefa. Vínculo apenas por caminho ao abrir,não autorização de escrita/limpeza.
- Usuário testou grupos/detalhes/O preservando seleção;2 fontes/16 linhas/inventário e14 vínculos preservados após reabrir. HD1 capturou563 e depois572 arquivos(9 novos vazios com padrão auxiliar),sem perda de entradas/metadados anteriores ou limite/erro.11 internos vinculados e3 no HD1.
- Testes host/UI/ASan/UBSan/API/PKG e limites/falhas históricos preservados. Acúmulo de auxiliares e subpastas físicas pendentes;sem inferir integridade por caminho. [B55](docs/versoes/b55.md). Sem Release/upload de PKG.

## 0.1.53/b54 — aprovado para Git em18/12/2026, sem Release

- Arquivos dos downloads pelo controle, troca de armazenamento,navegação de captura e detalhes somente leitura. Sem novas transições de credenciais/runtime filesystem pelo navegador;captura limitada/imutável.
- Usuário testou navegação/detalhes/retorno preservando seleção e aviso parcial do HD1.2 fontes/16 linhas,inventário e nova captura idênticos após reabrir:11 internos/255 no HD1,sem inferir listagem completa. Registro não consultado,instalador ocioso/vídeo/controle sem erros.
- Testes host/UI/ASan/UBSan/API/permissões/boot/PKG e falhas locais/limites preservados;subpastas/links/limites só cobertos em fixtures neste ciclo. [B54](docs/versoes/b54.md). Sem Release/upload de PKG.

## 0.1.52/b53 — aprovado para Git em18/12/2026, sem Release

- Catálogo de aplicativos pelo controle, filtros por armazenamento/reconhecimento, seleção/rolagem e detalhes somente leitura; consulta Quadrado permanece explícita/global.
- Usuário testou filtros/detalhes/retorno com seleção preservada; API confirmou2 fontes/16 linhas/inventário intactos e reabertura com47 candidatos não consultados/contadores zerados, sem consulta automática.
- Testes direcionados/ASan/UBSan/API/PKG e histórico de falhas locais preservados;20 combinações/falhas/limite128/nomes longos cobertos em fixtures, sem inferir execução física de todos esses casos. [B53](docs/versoes/b53.md). PKG somente local por instrução do usuário.

## 0.1.51/b52 — aprovado para Git em18/12/2026, sem Release

- Consulta explícita AppInstUtil pelo controle/API, serializada com o instalador, sem BGFT/registro de tarefas; erros distintos de ausência.
- Usuário consultou pelo Quadrado e voltou com O:47 candidatos,46 reconhecidos/1 não reconhecido,0 erros. Após reabrir,2 fontes/16 linhas/metadados preservados e47 candidatos não consultados, contadores zerados/sem consulta automática.
- Testes direcionados no computador e PKG concluídos; limites físicos/serviço/concorrência e histórico preservados. [B52](docs/versoes/b52.md). Publicação de PKG expressamente dispensada.

## 0.1.50/b51 — aprovado para Git em18/12/2026, sem Release

- Inventário inicial somente leitura antes dos workers, metadados/origem/duplicação e consulta pelo controle/API. Registro do sistema não consultado.
- Usuário testou navegação/retorno/reabertura;44 candidatos(13 internos/31 HD1),43 metadados válidos/1 indisponível errno2,2 fontes/16 tarefas preservadas. Relatório privado não inclui títulos/IDs do inventário.
- Fixtures/ASan/UBSan/UI/API/PKG passaram no computador no alcance registrado; make test completo não repetido. Falhas locais de EXDEV e retorno de bytes do leitor preservadas. [Evidências](docs/versoes/b51.md).
- Extração removida do escopo por decisão do usuário. Referência Kelvin Ries estudada sem importação de código. Futuras Releases exigem autorização específica; b51 sem publicação de PKG.

## 0.1.49/b50 — aprovado em16/12/2026

- Relatório por campos permitidos: versão, contagens, estados/códigos técnicos e armazenamento; nenhum URL/nome/caminho/host/credencial/log bruto ou envio automático.
- Controle: Configurações > Relatório, duas páginas, X atualiza, O volta. Web: download JSON somente GET, attachment/no-store. Consulta sem novo teste de escrita/instalação.
- Usuário testou páginas/atualizar/voltar e reabertura; agente conferiu JSON HTTP200/schema1, privacidade,2 fontes/16 tarefas idênticas antes/depois e após reabrir. Novo JSON preservou métricas e refletiu capacidade ao vivo.
- Testes direcionados de módulo/controle/ASan/UBSan, integração do relatório, regressão web/API e PKG passaram; make test completo não repetido no b50. Distinguir alcance físico de fixtures no computador. Clique manual de download pelo usuário e fault injection físico não exercitados. [Evidências e limites](docs/versoes/b50.md).


## 0.1.48/b49 — aprovado em16/12/2026

- Editar URL da fonte pelo controle com revisão/consentimento separado; preservar nome e URLs das tarefas já criadas. Recusar URL inválida, colisão, identidade alterada e falha de gravação, com persistência atômica.
- Usuário testou cancelamento, confirmação de a.pkg para a-b49.pkg, persistência ao reabrir, recusa de duplicada e prefixo inválido. Duas fontes e16 linhas da fila preservadas, sem exclusões pendentes.
- Regressão completa, catálogo/controle e25 casos HTTP com ASan/UBSan e empacotamento passaram no computador. Não inferir transferência pela nova URL, hashes físicos de arquivos/apps, reteste de todos os limites/TLS/concorrência ou nova reabertura após os dois últimos erros. [Evidências e limites](docs/versoes/b49.md).


## 0.1.47 b48 — importação de listas aprovada em15/12/2026

- Configurações: consulta de lista JSON em worker, limite64KiB/200 entradas, validação integral, prévia de novos/repetidos/nomes/endereços e consentimento separado. Nenhum PKG baixado automaticamente.
- Plano em memória e revisão do catálogo evitam importação parcial/sobrescrita de alteração concorrente; fontes repetidas preservam nomes existentes. Parser privado reforçado para campos ignorados, UTF-8/NUL/profundidade/tipos.
- PS4: usuário testou prévia/Voltar, importação de2 fontes próprias, persistência após reabrir, repetição0 novos/3 repetidos/2 total e lista inválida recusada inteira.16 tarefas idênticas em todas as conferências; nenhum GET de PKG registrado pela fixture.
- Regressão e testes relevantes/25 casos HTTP/ASan/UBSan/PKG passaram no computador; distinguir cobertura local do alcance físico. Fonte temporária encerrada, links e fila preservados. [Evidências e limites](docs/versoes/b48.md).

## 0.1.46 b47 — gestão de fontes aprovada em15/12/2026

- Quadrado no Início abre Editar nome/Remover fonte/Voltar; X mantém preparação do download. Configurações inclui Gerenciar links.
- Renomear preserva URL; remover atua somente no catálogo, com revisão/Voltar inicial, consentimento e confirmação. Identidade URL/nome reconferida sob mutex; scratch exclusivo sem reutilizar symlink/hardlink.
- Usuário testou cancelamentos, renomeação t.pkg→Teste e persistência; depois removeu a fonte e reabriu: catálogo vazio e16 tarefas idênticas. Vídeo/controle sem erro, sem operações repetidas. Não relidos hashes integrais de arquivos/apps nesse ciclo.
- Histórico preservado: novas tentativas25/26 falharam0bytes por servidor de fixture já encerrado;14 linhas originais intactas. Nenhuma limpeza automática.
- Regressão completa, testes de catálogo/controlador/ASan/UBSan e validação do PKG passaram. [Evidências e limites](docs/versoes/b47.md).

## 0.1.45 b46 / histórico 0.1.44 b45 — publicação aprovada em15/12/2026

- B45: biblioteca PKGs Baixados com filtros Todos/Interno/HD estendido, tarefa/tamanho/destino e ações nomeadas; usuário confirmou lista/filtros/menu e Voltar, fila14 linhas intacta.
- B46: Configurações navegáveis pelo controle, rotas para armazenamento, teclado de link e biblioteca; versão/pasta/endereço visíveis. Salvar retorna ao Início; cancelar não salva. Seleção da URL exata após deduplicação corrigida/testada no computador.
- PS4: URL própria digitada/salva pelo controle, preservada após reabrir e entrada única após repetição;14 tarefas idênticas e nenhuma transferência iniciada. Fonte temporária encerrada; nenhuma origem/aplicativo excluído.
- Regressão completa passou no b45; testes nativos/catálogo/ASan/UBSan e validação do PKG b46 passaram no computador. Seleção de URL antiga entre várias distintas permanece testada apenas no computador. Pixelização, catálogo de instalados, fontes completas, relatórios, USB, extração e robustez continuam pendentes.
- [B45](docs/versoes/b45.md), [b46 e evidências](docs/versoes/b46.md). Aprovação não libera publicação automática de versões seguintes.

## 0.1.43 b44 — ações nomeadas pelo controle aprovadas

- Conclusão do download distinguida da instalação, ID real da tarefa e menu Instalar/Excluir arquivo baixado/Voltar. Guardas de identidade mantidas; abrir menu não instala nem exclui.
- Testes no computador, validação de PKG e controle/renderizador passaram. Usuário testou revisão24/Voltar sem instalar e exclusão com consentimento. Nome físico/tarefa24 ausentes e14 outras tarefas idênticas antes/depois de reabrir, origens21/23 presentes e nenhum novo evento de operação após reabrir.
- Mantidos permissões/TLS/TITLE_ID e bloqueios de substituição. Sem polimento de resolução, nova instalação física ou exclusão externa pelo menu neste ensaio. [Evidências](docs/versoes/b44.md).
- Publicação autorizada em13/12/2026; versões seguintes exigem teste/aprovação próprios.

A linha de base inicial é o código técnico 0.1.16/b17. A marca do repositório é Caramelo PKG; o executável e os PKGs históricos ainda usam PS4 Download Manager. Esta organização documental não altera o comportamento do aplicativo.

O histórico anterior ao Git foi reconstruído a partir de registros existentes. Não representa commits feitos nas datas de cada teste.

## Evidência adicional no b43 — instalação própria acima de4GiB aprovada

- Fixture CRML00004/1.00 da tarefa23:5375524864bytes, confirmação pelo controle, BGFT completo, consulta do título e SHA-256 integral instalado/origem corretos no HD.
- Usuário confirmou abertura/notificação; após reabrir, arquivos integralmente relidos/hash original,14 linhas da fila idênticas e nenhuma repetição automática observada.
- Preparação local: modo de fixture5GiB, patch isolado LGPL-3.0 para reserva PlayGo do empacotador, validador original e servidor de arquivo único com Range acima de4GiB. A falha original foi no computador, não no console.
- Histórico preservado: origem22 excluída pelo painel de limpeza, pacote21 instalado em seguida; fonte5GiB restaurada para23. Não atribuir erro de64bits ao instalador por essa sequência.
- FTP SIZE retornou módulo32bits; leituras completas e hashes comprovam tamanho real correto. Causa específica do relatório FTP não comprovada.
- Publicação aprovada em13/12/2026. Sem novo build do gerenciador, alteração da Release ou limpeza das origens21/23. [Resultados e limites](docs/TESTE_PKG_ACIMA_4GIB.md).

## Evidência adicional no b43 — instalação completa21 e abertura aprovadas

- Sem código novo: fixture própria CRML00003/1.00,539885568bytes, instalada integralmente pelo controle. BGFT concluiu, nova consulta reconheceu o título; app.pkg instalado no HD e origem21 têm SHA-256 idêntico.
- Usuário confirmou abertura normal e notificação. Após reabrir, arquivos instalado/origem e hashes ficaram preservados,13 linhas da fila intactas e nenhum novo registro/remoção automática nos logs.
- Usuário autorizou publicar essas evidências. PKG, tag e anexos da Release b43 mantidos. Não valida PKG acima de4GiB nem autoriza apagar a origem21. [Resultados](docs/TESTE_INSTALACAO_COMPLETA_B43.md).

## 0.1.42 b43 — remoção do próprio teste pelo controle aprovada

- L2 abre revisão separada para remover somente o aplicativo de teste CRML00003/1.00. Voltar inicial, consentimento obrigatório e confirmação específica; PKG e tarefa21 mantidos.
- No PS4, consulta antes indicou título presente, AppUnInstall retornou0 e consulta depois indicou ausência. Usuário confirmou ícone removido.
- Reabertura preservou origem21 de539885568bytes/SHA-256, fila13 linhas idêntica e nenhuma repetição automática nos logs. O estado idle da nova abertura não é uma nova consulta AppExists.
- B40 cancelou a transferência mas não provou limpeza; b41 bloqueou retry por registro residual; b42 comprovou essa distinção. Falhas e limites preservados, sem atribuir sucesso completo aos builds anteriores.
- Usuário aprovou publicação e Release b43. Extração, instalação de PKGs grandes, atualizações/DLC e segundo plano continuam pendentes. [Registro](docs/versoes/b43.md).

## 0.1.41 b42 — candidato local, registro residual após cancelamento

- B41 bloqueou retry21 por título registrado, com ícone/barra relatados; stop/unregister0 não provou limpeza do aplicativo.
- Nova consulta após parar separa ausência confirmada, registro pendente e falha de conferência; mensagens não declaram sucesso amplo sem essa verificação.
- Nenhuma substituição, desinstalação automática ou alteração do banco de dados. [Registro](docs/versoes/b42.md).

## 0.1.40 b41 — candidato local, confirmação de cancelamento

- Cancelamento físico21 passou no b40; feedback foi relatado como insuficiente.
- Distingue pedido/conclusão/falha, mostra progresso histórico e solicita notificação única após encerramento confirmado.
- Inclui fixture própria CRML00003, sem alterar parada/desregistro, permissões ou o PKG normal com seus dados neutros.
- Testes locais/pacote passaram; físico/aprovação b41 pendentes. [Registro](docs/versoes/b41.md).

## 0.1.39 b40 — exclusão interna e persistência aprovadas

- PS4: tarefa20 excluída pelo controle, arquivo/nome removidos,6619136bytes devolvidos,12 outras tarefas preservadas e ausência mantida após reabrir. Publicação aprovada em12/12/2026; distribuição por Releases autorizada.

- B39 físico permitiu revisão/consentimento20, mas unlink_relative/errno1 recusou a exclusão e preservou arquivo/hash.
- Permite alternativa absoluta já validada por identidade também para EPERM de remoção relativa, sem alteração de credenciais; EPERM na abertura e EACCES/ENOENT continuam recusados.
- Reprodução antes/depois, testes direcionados/sanitizadores e ensaio físico passaram no alcance documentado. [Registro](docs/versoes/b40.md).

## 0.1.38 b39 — candidato local para a recusa interna b38

- Diagnóstico por etapa/errno na revisão e remoção; UID efetivo consultado nativamente no PS4.
- Alternativa absoluta apenas em EINVAL/ENOSYS, com identidade do pai/arquivo e demais guardas mantidas; outros erros recusados.
- B38 físico falhou na revisão20 sem excluir; causa específica não comprovada. [Registro e limites](docs/versoes/b39.md).

## 0.1.37 b38 — candidato local, exclusão interna pelo controle

- Revisão mostra armazenamento interno; consentimento e identidade conferidos antes de unlink relativo do arquivo na pasta de downloads do Caramelo.
- Resultado interno distingue remoção imediata da limpeza externa em duas fases. Reservas e caminhos fora da pasta são recusados; sem desinstalação.
- Testes locais e pacote validados; teste físico e aprovação pendentes. [Limites](docs/versoes/b38.md).

## 0.1.36 b37 — exclusão pelo controle e limpeza completa aprovadas

- PS4: tarefa19 excluída pelo controle, conteúdo0B/409 e unlink após reabrir confirmados; outras13 tarefas e app instalado/hash preservados. Publicação autorizada em12/12/2026.

- Downloads/Quadrado: revisar e confirmar exclusão do pacote baixado no HD, com Voltar padrão e consentimento obrigatório.
- Identidade novamente conferida sob mutex; reutiliza limpeza por descritor sem desinstalar o aplicativo. Mostra conteúdo liberado e unlink ainda dependente de reabrir.
- Exclusão interna pelo controle continua pendente. [Limites e testes](docs/versoes/b37.md).

## 0.1.35 b36 — instalação pelo controle, abertura e limpeza aprovadas

- PS4: CRML00002 confirmado pelo controle, instalado/hash correto, aberto/notificação confirmada e origem18 limpa (conteúdo/nome), outras13 tarefas preservadas. Publicação aprovada em12/12/2026.
- Downloads: X abre revisão de PKG concluído, com Voltar padrão, consentimento por Quadrado e confirmação explícita; Triângulo abre progresso nativo.
- Snapshot com trylock/cache, confirmação separada para cancelar, IDs conferidos e integração com o mesmo instalador b35.
- Novo homebrew próprio CRML00002 preparado para o ensaio pelo controle; não substitui o teste anterior. [Limites e testes](docs/versoes/b36.md).

## 0.1.34 b35 — instalação, abertura e limpeza aprovadas

- Homebrew próprio6619136bytes instalado no HD com SHA256 correto; usuário confirmou abertura/notificação, origem17 limpa (conteúdo e nome após reabrir), outras13 tarefas preservadas. Publicação aprovada em12/12/2026.
- Fonte local aceita query e forma absoluta somente da própria rota/origem; recusa paths/autoridades diferentes.
- Diagnóstico do caminho e tamanho da query, sem seus valores; alvo até2048bytes.
- B34 mediu GET, flags0x6→0x2 e404/BGFT0x80991404, sem instalação confirmada. [Limites e testes](docs/versoes/b35.md).

## 0.1.33 b34 — histórico da falha404, incluído na publicação b35

- Servidor HTTP do instalador define clientes bloqueantes explicitamente, com timeouts e diagnóstico por etapa.
- Reprodução controlada de herança O_NONBLOCK falha no código b33 e passa no b34; não comprova causa física ainda.
- Teste físico b33 preservado: registro passou, progresso0x80431064 sem bytes observados; própria tarefa parada/desregistrada, arquivo íntegro. [Registro e limites](docs/versoes/b34.md).

## 0.1.32 b33 — histórico da falha HTTP, incluído na publicação b35

- Instalação experimental de aplicativos base novos: confirmação de identidade, reserva do arquivo, fonte loopback HEAD/Range, BGFT e progresso64bits.
- Cancelamento da própria tarefa e journal de interrupção, sem substituição/desinstalação automática; novo fluxo web/API.
- Homebrew próprio CRML00001 preparado para o primeiro teste; teste físico e aprovação de publicação pendentes. [Limites e evidências](docs/versoes/b33.md).

## 0.1.31 b32 — preparação aprovada em12/12/2026

- Inspeção somente leitura de PKG concluído e diagnóstico explícito dos serviços AppInstUtil/BGFT.
- Instalação real desabilitada; diagnóstico físico dos serviços passou com retorno zero, fila/espaço preservados e cache sem reinicialização. Instalação real pendente. [Detalhes e limites](docs/versoes/b32.md).

## 0.1.30 b31 —5GiB e limpeza completa aprovados

- HD:5GiB pela fila normal, quatro conexões e SHA256 integral correto; conteúdo e nome removidos em duas etapas, espaço restabelecido.
- Limpeza por descritor NOFOLLOW/fstat e identidade, com log de etapa/errno; preserva guardas de proprietário/modo/nlink e não altera contexto durante uso.
- Histórico b30 preservado: liberação de conteúdo passou, mas unlink ao reabrir falhou. B31 foi validado no PS4 com lstat ENOSYS/78 e exclusão das tarefas15/16.
- Publicação autorizada em12/12/2026. Não comprova instalação de PKGs, perda de energia, remoção a quente ou uso prolongado. [Evidências e limites](docs/versoes/b31.md).

## Validação adicional do b29 — reabertura externa aprovada

- Recuperação de9109504 bytes, retomada dos96MiB com quatro conexões e SHA256 final correto após salvar/encerrar e reabrir com o HD conectado.
- Arquivos concluídos conferidos permaneceram intactos; sem alteração de código/PKG, sem novo build.
- Publicação documental autorizada em11/12/2026. [Procedimento, evidências e limites](docs/TESTE_REABERTURA_B29.md).

## 0.1.28 b29 — HD na fila normal aprovado

- HD privado como destino da fila normal sem teto64MiB, por descritores reservados; oito novas tarefas por HD por abertura e nomes físicos gerados.
- PS4:96MiB/quatro conexões/hash, pausa/retomada na mesma abertura, HTTPS externo e interno/hash e preservação do concluído passaram.
- Retomada externa após reabrir e testes manuais detalhados pendentes. Publicação b29 autorizada em11/12/2026; próxima etapa é o teste físico de reabertura externa. [Evidência e limites](docs/versoes/b29.md).

## 0.1.27 b28 — escrita em uso e download no HD aprovados

- Descritores reservados no bootstrap permitem IO em execução sem trocar contexto de credenciais/cwd/root.
- HTTP externo16MiB com SHA-256 correto, arquivo preservado ao repetir prova e HTTPS interno estrito/hash confirmados no PS4.
- Backend experimental:64MiB, uma conexão e uma tarefa por abertura; arquivo reservado, sem fila/retomada externa.
- Usuário aprovou publicação em11/12/2026 e pediu prosseguir à fila normal. [Resultado e limites](docs/versoes/b28.md).

## 0.1.26 b27 — escrita inicial no HD aprovada

- Separa preparação do contêiner e criação da subpasta pelo proprietário UID1; preserva privacidade0700 sem reabrir como UID0.
- Arquivo exclusivo criado, gravado, fsync, lido/comparado e removido no console: passed/complete/errno0. Snapshot restaurado antes do perfil1 e168CAs.
- Usuário aprovou publicação em11/12/2026. Escrita durante uso/download externo ainda pendentes.
- [Registro e limites](docs/versoes/b27.md).

## 0.1.23–0.1.25 b24–b26 — diagnóstico e falhas preservados

- b24 diferenciou HD não detectado e abertura absoluta/relativa.
- b25 falhou ao salvar cwd por open ponto/errno22.
- b26 usa absoluto, mas a preparação UID0 não continua no contêiner privado UID1 e downloads fica ausente.
- [b24](docs/versoes/b24.md), [b25](docs/versoes/b25.md), [b26](docs/versoes/b26.md). Inclusão histórica autorizada com b27, sem aprovações individuais retroativas.

## 0.1.22 b23 — consulta do HD estendido aprovada

- Captura somente leitura por caminho absoluto antes de restaurar o contexto do aplicativo; consulta de capacidade pelo descritor, com status diagnostic_only e escrita bloqueada.
- Usuário confirmou HD 1 e capacidade; API confirmou 286,8 GiB livres de 929,7 GiB. Publicação autorizada em 8/12/2026.
- O controle interno também retorna EINVAL na abertura relativa. O HD 2 é uma posição fixa e sua ausência ainda aparece como erro genérico.
- Suíte local, ASan/UBSan dos testes específicos e validação do pacote passaram; não equivalem a escrita externa validada.
- [Resultado, limites e aprovação](docs/versoes/b23.md).

## 0.1.19–0.1.21 b20–b22 — tentativas de acesso externo

- b20 acrescentou consulta e verificação explícita da pasta própria; console retornou open/ENOENT.
- b21 preservou /mnt; captura funcionou e abertura relativa retornou EINVAL.
- b22 usou chamada nativa e tentativa sem O_DIRECTORY mantendo as verificações de tipo/links; falha permaneceu.
- Registros negativos preservados na atualização b23, sem commits ou aprovações individuais retroativas: [b20](docs/versoes/b20.md), [b21](docs/versoes/b21.md), [b22](docs/versoes/b22.md).

## 0.1.18 b19 — navegação nativa aprovada

- Renderizador próprio em C com VideoOut 1920 × 1080, dois buffers, DualShock 4 por Pad/UserService, menu, teclado para URLs e confirmação separada de download.
- Catálogo persistente no console; botão web para enviar os links já salvos no navegador. Diagnósticos de vídeo/controle em `/api/state`.
- Testes de regressão, renderizador, catálogo, falhas de vídeo e ASan/UBSan passaram no computador; PKG compilado e validado.
- Usuário confirmou navegação no PS4 e aprovou a publicação em 7/12/2026. Relatou imagem pixelada e adiou o polimento visual. Não foi registrado reteste físico de cada operação de download/arquivo após a integração nativa.
- Próxima etapa: HD configurado como armazenamento estendido do PS4; suporte ainda pendente.
- [Registro e aprovação](docs/versoes/b19.md)

## 0.1.17 b18 — identidade visual e página aprovada

- Tela Início web com catálogo local, importação de links, seleção/preparação de downloads e tema preto/branco/azul; capa/ícone e logo fornecidos pelo usuário.
- Usuário confirmou instalação e acesso pela rede; a TV permaneceu preta porque ainda não havia renderizador nativo.
- Registro incorporado ao histórico da atualização b19; sem aprovação individual retroativa de release.
- [Registro completo](docs/versoes/b18.md)

## 0.1.16 b17

- Alteração: Configurações montadas a partir dos backups original e concedido da SDK.
- Resultado: Perfil 1 passou em escrita, espaço e 168 CAs; HTTPS/hash e recusa de certificado inválido passaram.
- Falha ou pendência: Interface na TV, USB, extração, instalação e segundo plano continuam fora desta etapa.
- [Registro completo](docs/versoes/b17.md)

## 0.1.15 b16

- Alteração: Descritor da raiz original e tentativa pública de fchdir/chroot.
- Resultado: chroot foi recusado; fallback recuperou HTTPS e hash.
- Falha ou pendência: Espaço ficou indisponível no fallback; os três requisitos não coexistiam.
- [Registro completo](docs/versoes/b16.md)

## 0.1.14 b15

- Alteração: setregid/setreuid e conferência dos quatro IDs; erro de CAs detalhado.
- Resultado: IDs originais, espaço e escrita confirmados.
- Falha ou pendência: HTTPS ainda falhou; GetCaList retornou 0x80020002/ENOENT.
- [Registro completo](docs/versoes/b15.md)

## 0.1.13 b14

- Alteração: Rede e certificados inicializados antes da seleção de armazenamento.
- Resultado: CAs disponíveis antes da mudança; espaço e escrita mantidos.
- Falha ou pendência: HTTPS continuou falhando; mudar somente a ordem não resolveu.
- [Registro completo](docs/versoes/b14.md)

## 0.1.12 b13

- Alteração: seteuid recupera o euid salvo e exige novamente os testes de escrita.
- Resultado: Espaço e escrita passaram juntos; retomada após reabrir concluiu com hash correto.
- Falha ou pendência: HTTPS regrediu: certificado não confiável e lista de CAs inacessível.
- [Registro completo](docs/versoes/b13.md)

## 0.1.11 b12

- Alteração: Compatibilidade de mode_t/nlink_t e asserções dos offsets nativos.
- Resultado: Tamanho de 16 MiB, I/O, operações de arquivos, pausa, HTTPS e hashes passaram.
- Falha ou pendência: Espaço permaneceu recusado com as credenciais totalmente originais.
- [Registro completo](docs/versoes/b12.md)

## 0.1.10 b11

- Alteração: Fallback por open(O_NOFOLLOW) e fstat para arquivos comuns/diretórios.
- Resultado: Primeiro download de 16 MiB concluiu com quatro conexões.
- Falha ou pendência: Listagem exibiu 32832 bytes; a ABI dos metadados ainda estava desalinhada.
- [Registro completo](docs/versoes/b11.md)

## 0.1.9 b10

- Alteração: lstat nativo e readlink apenas para links simbólicos.
- Resultado: Resolução retornou EPERM com as credenciais originais.
- Falha ou pendência: A chamada nativa também precisava de alternativa compatível com o contexto.
- [Registro completo](docs/versoes/b10.md)

## 0.1.8 b9

- Alteração: Comparação de I/O antes/depois da concessão e restauração automática.
- Resultado: A mudança de credenciais removeu escrita; restaurar o backup recuperou I/O.
- Falha ou pendência: Com o contexto original, a listagem voltou a ser recusada.
- [Registro completo](docs/versoes/b09.md)

## 0.1.7 b8

- Alteração: Resolvedor de componentes com syscall readlink e confinamento de raiz.
- Resultado: Listagem passou; download encontrou arquivo e intervalos.
- Falha ou pendência: Criação do arquivo e persistência da fila falharam com Permission denied.
- [Registro completo](docs/versoes/b08.md)

## 0.1.6 b7

- Alteração: Tratamento da combinação exata -1/errno 0x100 apenas na leitura de versão.
- Resultado: Permissões e espaço foram confirmados; listagem posteriormente retornou 409.
- Falha ou pendência: realpath da libc não era utilizável nesse backend.
- [Registro completo](docs/versoes/b07.md)

## 0.1.5 b6

- Alteração: Consulta da SDK, backup, concessão e restauração de permissões.
- Resultado: A versão retornou -1 com errno 256 e foi recusada conservadoramente.
- Falha ou pendência: A concessão não foi tentada com ABI não reconhecida.
- [Registro completo](docs/versoes/b06.md)

## 0.1.4 b5

- Alteração: Erros da consulta passaram a ser observáveis no log e na página.
- Resultado: EPERM foi confirmado no PS4.
- Falha ou pendência: Não se deve exibir valor desconhecido como disco cheio.
- [Registro completo](docs/versoes/b05.md)

## 0.1.3 b4

- Alteração: Uso de sceKernelGetProcessTime e fstatfs em diretório aberto.
- Resultado: Relógio avançou; a consulta de espaço permaneceu indisponível.
- Falha ou pendência: Foi preciso investigar o erro de acesso ao volume.
- [Registro completo](docs/versoes/b04.md)

## 0.1.2 b3

- Alteração: Incluídos os stubs abertos libc.prx e libSceFios2.prx do exemplo OpenOrbis.
- Resultado: Diagnóstico abriu; gerenciador serviu a página pela rede.
- Falha ou pendência: Relógio e espaço ainda apresentavam valores incorretos.
- [Registro completo](docs/versoes/b03.md)

## 0.1.1 b2

- Alteração: Inclusão de right.sprx e notificações; criado Boot Probe separado.
- Resultado: Gerenciador e diagnóstico mínimo falharam na abertura.
- Falha ou pendência: A hipótese de right.sprx como causa não foi confirmada.
- [Registro completo](docs/versoes/b02.md)

## 0.1.0 b1

- Alteração: PKG instala, mas a abertura acusa dados corrompidos.
- Resultado: Testes locais e empacotamento não comprovam execução no console.
- Falha ou pendência: Abertura falhou; sem notificação ou código CE informado.
- [Registro completo](docs/versoes/b01.md)
