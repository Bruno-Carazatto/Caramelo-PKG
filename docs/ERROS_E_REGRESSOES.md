# Erros e regressões

B54 aprovado para Git sem Release:navegação/detalhes e retorno com seleção confirmados,preservação de2 fontes/16 tarefas/captura após reabrir. **HD1 parcial:255 arquivos atingem256 nós incluindo raiz**;não representa total físico nem autoriza excluir arquivos auxiliares. Não há subpastas nessa captura física;fixtures cobrem navegação aninhada,links e limites. Helper de edição teve assert de substring desatualizada e fixture teve indentação rejeitada;corrigidos antes dos testes finais. Leitura real sem erros;pixelização/limites históricos mantidos. [B54](versoes/b54.md).

B53 aprovado para Git sem Release: filtros/detalhes/retorno confirmados pelo usuário; preservação de2 fontes/16 tarefas após reabrir. Primeiro preflight encontrou consulta já concluída; usuário confirmou Quadrado, sem inferir consulta automática. Reabertura posterior sem Quadrado confirmou47 não consultados/contadores zerados. Fixtures corrigiram truncamento de TitleID/content ID; execução de binário antigo descartada e testes finais recompilados. Socket bloqueado no sandbox, repetição loopback autorizada passou. Pixelização/limites históricos permanecem. [B53](versoes/b53.md).

B52 aprovado para Git sem Release:47 consultas físicas,46 reconhecidos/1 não reconhecido(NPXS39041),0 erros; não reconhecimento não prova corrupção. Após reabrir, fontes/fila/metadados preservados e consulta zerada, sem ação automática. Possível truncamento de cópia de TITLE_ID corrigido antes do build/testes; falhas de término/concorrência só exercitadas por mocks no computador. Pixelização permanece. [B52](versoes/b52.md).

B51 aprovado para Git, sem Release:44 candidatos/captura/navegação/reabertura e privacidade preservados. Um app.pkg indisponível na captura com errno2 não comprova corrupção/remoção. Registro/licença/abertura ainda não consultados. EXDEV da fixture e retorno booleano indevido do leitor corrigidos no preparo e mantidos no histórico. [Registro](versoes/b51.md).

B50 aprovado: relatório/JSON/privacidade e16 tarefas preservadas após reabrir no alcance registrado. Durante preparo, GCC acusou possível truncamento no texto; limitado antes do build final. Teste antigo que selecionava a última opção foi ajustado para Importar após adicionar Relatório como sexta linha. Indicadores de acesso externo distinguidos do interno/HD ausente. Capacidade ao vivo muda SHA do JSON sem indicar regressão. Log bruto não integra relatório; campos permitidos são validados separadamente. [Registro](versoes/b50.md).

B49 aprovado em16/12/2026: fonte editada/cancelada/persistente e recusas de duplicada/inválida preservaram16 tarefas. Log mantém sessões e validação inicial da URL não registra recusa própria; distinguir relato de erro do usuário, estado final lido por API e eventos de gravação. Limites de teste e identidade ABA preservados; publicação autorizada após teste físico. [Registro](versoes/b49.md).

B48 aprovado: prévia, cancelamento, importação, persistência, repetição e recusa integral passaram no PS4 para lista própria pequena por HTTP. Validação inicial só inspecionava campos conhecidos; reforçada no computador para conferir JSON integral/UTF-8/NUL/profundidade/tipo de nome. Erro de indentação do getter corrigido antes de testes. Janela móvel do log exige âncora retida, pois comparação de prefixo pode incluir confirmações antigas. [Registro](versoes/b48.md).

B47 aprovado: gestão de metadados passou no PS4 com catálogo/nome/URL e16 tarefas preservadas nos cenários descritos. Tentativas de download25/26 falharam0bytes/no answer0x8041013d porque o servidor temporário estava encerrado; logs de adição/retry separados das ações de fonte, sem atribuir causa de seleção. Scratch exclusivo e recusa de identidade alterada testados no computador; nenhuma falha física de gravação observada no ciclo. [Registro](versoes/b47.md).

B45/b46 aprovados em15/12/2026. B45: preparação restrita não criou loopback; repetição autorizada passou; falha de compile por indentação de teste corrigida, execução acidental de binário antigo descartada como evidência. B46: seleção do último item após deduplicação corrigida para URL exata; teste de múltiplas URLs passou no computador, sem relato físico dessa falha. Cadastro/persistência/entrada única passaram no PS4; não atribuir esse ensaio de uma URL ao teste de seleção entre várias. [B45](versoes/b45.md), [b46](versoes/b46.md).

B44 aprovado: menu nomeado elimina atalhos diretos ambíguos, sem causa única comprovada para seleção incorreta anterior. Teste24 registrou open_relative22/unlink_relative1, contornados pelas alternativas absolutas já validadas no b40; exclusão final e persistência passaram. Sem alteração de permissões/TLS ou regressão física observada no cenário testado. [Registro](versoes/b44.md).

Ciclo23 acima de4GiB aprovado:5375524864bytes efetivamente lidos tanto no instalado quanto na origem, SHA-256 original idêntico, abertura/notificação e reabertura confirmadas,14 linhas intactas. FTP SIZE reportou1080557568 (módulo32bits); isso não é truncamento do pacote, como comprovado pela leitura integral/hash. Falha PlayGo original foi no empacotador do computador; patch isolado/validação e histórico da exclusão22 seguidos de instalação21 estão preservados. [Consolidado](resultados/ps4-tarefa23-abertura-reabertura-acima4gib.json), [roteiro](TESTE_PKG_ACIMA_4GIB.md).

Ensaio local acima de4GiB13/12: logs confirmaram exclusão da origem22 pelo painel native-cleanup e instalação do pacote21/CRML00003 de514,9MiB em seguida. Instalação do CRML00004 ainda não testada; não confundir seleção de ação com regressão comprovada do instalador. Restauração isolada em tarefa23, preservando21 e sem repetir instalação por API. [Registro](resultados/ps4-tarefa22-excluida-tarefa21-instalada.json).

B43 local trata o registro residual com remoção explicitamente confirmada do próprio aplicativo CRML00003. AppUnInstall remove o título completo, não só um registro; L2 tem aviso próprio e preserva o pacote da fila. Ausência de título só é declarada após nova AppExists. Teste físico b43: remoção0 e nova consulta ausente; PKG21/hash e fila preservados. Usuário confirmou ícone ausente; reabertura preservou arquivo/hash e fila sem repetição automática observada. Não houve nova AppExists ao reabrir. [Reabertura](resultados/ps4-b43-reabertura-origem21-preservada.json). [Evidência](resultados/ps4-b43-remocao-teste-confirmada.json), [roteiro](versoes/b43.md).

B42 físico confirmou registro residual: consulta antes CRML00003=ausente, depois de stop/unregister0=presente. Aviso correto relatado; fonte/hash e12 outras tarefas preservados. Não confundir diagnóstico validado com limpeza completa ou ausência após idle/reabrir. [Evidência](resultados/ps4-b42-registro-residual-confirmado.json). Próxima limpeza precisa de identificação/consentimento próprios; nenhuma desinstalação automática foi feita.

B41: retry21 bloqueado por título registrado, ícone com barra relatado, fonte/hash preservados e nenhum novo BGFT. Stop/unregister0 anterior prova parada, não limpeza completa do registro. B42 local consulta presença pós-parada e diferencia pendência de conclusão. Não usar FTP/ausência de Notificações como prova de título removido. [Evidência](resultados/ps4-b41-titulo-residual-tarefa21.json), [candidato](versoes/b42.md).

B40: cancelamento21 pelo controle confirmado (stop/unregister0, busy=false, fonte/hash e12 outras tarefas intactos); retorno visual insuficiente relatado. B41 local distingue pedido/conclusão, rotula último progresso e solicita notificação única. Testes locais passaram; físico/aprovação pendentes. [Evidência](resultados/ps4-b40-cancelamento-tarefa21.json), [candidato](versoes/b41.md).

B40 aprovado após conferência de persistência: exclusão20 completa durante uso, ausência mantida após reabrir,12 outras linhas preservadas. Hash instalado conferido imediatamente após excluir; usuário confirmou posterior remoção/movimentação manual do homebrew. Não tratar indisponibilidade FTP posterior como regressão nem inventar novo hash. [Registro](versoes/b40.md).

B40 físico: alternativa absoluta de unlink passou após retorno relativo1; arquivo/nome/tarefa20 ausentes imediatamente,6619136bytes devolvidos,12 outras linhas e app instalado/hash preservados. Reabertura para persistência e aprovação de publicação pendentes. Não atribuir razão específica ao EPERM sem prova. [Registro](versoes/b40.md).

B39 físico: abertura relativa20 retornou22, alternativa absoluta permitiu revisão/consentimento; unlink relativo retornou1/EPERM e preservou o conteúdo. B40 local permite tentar unlink absoluto validado também nesse retorno, sem alterar permissões. Reprodução falha antes/passa depois e recusas passaram no computador; execução física pendente. [Registro](versoes/b40.md).

B38 físico falhou ao abrir a revisão20: erro genérico, sem consentimento/exclusão; arquivo/hash preservados. B39 local acrescenta estágio/errno e alternativa absoluta restrita a EINVAL/ENOSYS, sem causa específica comprovada ou teste físico ainda. [Falha](versoes/b38.md#falha-física-da-revisão20), [candidato](versoes/b39.md).

B38 local: exclusão interna por descritor, guardas de identidade/links/reserva e falha de permissão testadas no computador. Falha de persistência após unlink é informada, sem garantia contra queda de energia. Toolchain temporária e OpenSSL do empacotador restaurados; não são falhas físicas do console. [Registro](versoes/b38.md). Teste físico pendente.

B37 aprovado em12/12/2026: tarefa19 excluída pelo controle, conteúdo0B e unlink após reabrir confirmados; outras13 tarefas e app instalado/hash preservados. Duas fases continuam necessárias; exclusão interna pelo controle e pixelização permanecem pendentes. [Registro](versoes/b37.md).

B36 aprovado em12/12/2026: confirmação pelo controle, instalação/hash, abertura/notificação e limpeza18 completas. Correção local da mensagem de consentimento antiga e recusa de token/tarefa alterados preservadas no [registro](versoes/b36.md). Cancelamento físico e polimento da imagem continuam pendentes.

Histórico b33 na publicação b35: instalação com ABI64bits, origem reservada, falhas/cancelamento e interrupção cobertos por backend simulado. Sufixo17caracteres do Content ID do aplicativo teste foi recusado antes do empacotamento e corrigido para16. [Limites e registro](versoes/b33.md). Teste físico b33 falhou0x80431064 antes de transferir bytes, depois de confirmar/registrar o pacote; tarefa própria parada/desregistrada com sucesso, hash do pacote preservado. [B34 histórico](versoes/b34.md) corrige herança O_NONBLOCK reproduzida no computador e adiciona logs; B34 mediu flags0x6→0x2 e GET recebido, seguido de rota recusada404/BGFT0x80991404. [B35 aprovado](versoes/b35.md) aceita query/forma absoluta da própria rota e registra caminho sem query. B35 mediu /package.pkg com query89/116bytes e completou a transferência; AppExists e hash do app.pkg instalado no HD passaram. Usuário confirmou abertura/notificação; conteúdo17 liberado e nome removido com unlink confirmado após reabrir. Publicação b35 e seu histórico de investigação aprovados em12/12/2026. Send32 em leitores parciais observado, sem erro final do BGFT; não ocultar essas linhas. [Evidência](resultados/ps4-b35-instalacao-sucesso-sistema.json).

Preparação b32 aprovada em12/12/2026: divergência32/64bits na ABI BGFT, correção da suposição de APP_VER, limite do LeakSanitizer sob ptrace e correção do teste de resposta404. [Registro e limites](versoes/b32.md). Diagnóstico dos serviços passou no PS4 em12/12/2026; instalação real continua pendente.

**Evidência b31 aprovada em12/12/2026:** unlink da tarefa15 passou no PS4. A chamada libc lstat retornou ENOSYS/78, enquanto a conferência por descriptor permitiu concluir com as guardas mantidas.5GiB/hash passaram; conteúdo e nome da tarefa16 foram removidos e o espaço voltou ao valor anterior. [Registro](versoes/b31.md), incluído na atualização autorizada.

Candidato b30 corrige localmente a falta de limpeza de concluídos externos. Não confundir retirar uma linha com apagar arquivo; liberação e unlink são confirmados em etapas distintas. [Registro](versoes/b30.md): teste físico parcial confirmou liberação de16MiB/conteúdo/espaço. Unlink após reabrir falhou no b30; correção/diagnóstico b31 validados no PS4 e aprovados para publicação.

**Evidência posterior aprovada:** reabertura externa b29 passou com checkpoint exato e hash integral, sem novo ajuste. [Relatório](TESTE_REABERTURA_B29.md). FTP550 para checkpoint privado foi preservado como limite de observação, sem mudança de permissões. Publicação dessa evidência autorizada em11/12/2026.

B29 aprovado: [falhas de preparação, correções e limites](versoes/b29.md#falhas-encontradas-nesta-preparação). Testes físicos via API b29 passaram (96MiB/hash, pausa/retomada em uso, HTTPS interno/externo); reabertura externa validada depois, no mesmo build, no alcance do relatório acima. Não implica perda de energia ou remoção a quente.

Consulte este catálogo antes de repetir uma hipótese. Os resultados valem para o ambiente registrado; não são uma garantia de compatibilidade com todo firmware ou desbloqueio.

| ID | Sintoma | Onde ocorreu | Resultado ou tratamento | Registro |
| --- | --- | --- | --- | --- |
| E01 | Aplicativo acusa dados corrompidos | b1–b2 | Faltavam módulos de runtime abertos exigidos pelo pacote de exemplo; o b3 abriu ao incluí-los. | [b03](versoes/b03.md) |
| E02 | Uptime permanece em zero | b3 | A adaptação passou a usar o relógio nativo sceKernelGetProcessTime. | [b04](versoes/b04.md) |
| E03 | Espaço zerado ou indisponível | b3–b7 | statvfs não preenchia a saída; a consulta nativa revelou EPERM. | [b05](versoes/b05.md) |
| E04 | Versão da SDK parece indisponível | b6 | Somente a consulta de versão admite o retorno -1/errno 0x100 conhecido. | [b07](versoes/b07.md) |
| E05 | Folder outside the allowed drives | b7, b9–b10 | Alternativas para realpath/readlink/lstat foram necessárias; erros continuam bloqueando acesso. | [b11](versoes/b11.md) |
| E06 | Permission denied ao criar arquivo/fila | b8–b16 | A concessão alterou credenciais; perfis do b17 passaram em escrita, espaço e CAs juntos. | [b17](versoes/b17.md) |
| E07 | 16 MiB aparecem como 32832 bytes | b11 | Corrigida a ABI de struct stat; tamanho conhecido e dados físicos conferidos. | [b12](versoes/b12.md) |
| E08 | Certificado confiável é recusado após mudar contexto | b13–b15 | Ordem de inicialização e IDs não bastaram; perfil 1 do b17 preservou o contexto do aplicativo e manteve CAs acessíveis. | [b17](versoes/b17.md) |
| E09 | Chroot retorna EPERM | b16 | A tentativa foi recusada; restauração completa funcionou. O b17 usa somente quadros capturados da SDK. | [b16](versoes/b16.md) |
| E10 | Extração do PKG de referência falha no leitor | Estudo PS4 Xplorer | A inspeção ficou incompleta. Não foi comprovado se o problema era arquivo ou compatibilidade da ferramenta; não declarar o app corrompido. | [b08](versoes/b08.md) |
| E11 | Tela preta com web funcionando | b18 | O build não inicializava vídeo/controle. B19 acrescentou renderizador; navegação confirmada pelo usuário. | [b18](versoes/b18.md), [b19](versoes/b19.md) |
| E12 | Imagem nativa um pouco pixelada | b19 | Relato do usuário; causa física não isolada. Polimento adiado; navegação e publicação aprovadas com essa limitação. | [b19](versoes/b19.md) |
| E13 | HD visível por FTP, ENOENT no aplicativo | b20–b23 | Captura absoluta inicial no b23 permite consultar capacidade; não autoriza escrita. | [b23](versoes/b23.md) |
| E14 | Abertura relativa retorna EINVAL | b21–b23 | Chamada nativa e remoção condicionada de O_DIRECTORY não resolveram; controle interno também falha. Causa aberta. | [b21](versoes/b21.md), [b22](versoes/b22.md), [b23](versoes/b23.md) |
| E15 | HD 2 ausente exibido como erro genérico | b23 | Entrada fixa; captura absoluta retorna ENOENT. b24 passou a distinguir a observação inicial; não infere ausência apenas de ENOENT no sandbox. | [b23](versoes/b23.md) |
| E16 | open ponto falha em save_cwd/errno22 | b25 | Bootstrap relativo abandonado; b26–b27 usam apenas absoluto. | [b25](versoes/b25.md) |
| E17 | UID0 não continua em pasta0700 do UID1; downloads ausente | b26 | b27 prepara somente contêiner; proprietário valida/cria subpasta. IO inicial passou. | [b27](versoes/b27.md) |
| E18 | Conteúdo0B liberado, mas pedido de exclusão permanece ao reabrir | b30 | Log unlink passed=0; subetapa/errno não disponíveis. lstat direto é hipótese reproduzida localmente, ainda sem causa física isolada. B31 passou no PS4 com descriptor NOFOLLOW, log de lstat ENOSYS/78 e confirmação de exclusão das tarefas15/16. O errno não foi medido retroativamente no b30. | [b30](versoes/b30.md), [b31](versoes/b31.md) |

## Como registrar um novo erro

Anote a versão exata, o ambiente, o gatilho, o texto/código literal, os passos para reproduzir, a hipótese, o teste que a confirma ou refuta e o resultado depois do ajuste. Preserve a regressão mesmo depois de corrigi-la. Use o [modelo de investigação](modelos/INVESTIGACAO.md).
