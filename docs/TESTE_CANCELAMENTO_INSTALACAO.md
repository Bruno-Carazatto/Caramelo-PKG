# Teste físico de cancelamento de instalação pelo controle

12/12/2026. **Preparado localmente e na fila do PS4; cancelamento físico confirmado no b40; feedback insuficiente relatado. Persistência/limpeza pendentes, sem aprovação de publicação deste avanço.** Caramelo permanece0.1.39/b40; não foi necessário gerar/instalar outro build do gerenciador. Oficial b40/Release v0.1.39-b40, registro73367f4. Alterações locais apenas para criar uma fixture própria separada: modo --cancel-install-fixture no build e ramo condicional do executável mínimo, não compilado no gerenciador normal.

## Fixture própria

Caramelo - Teste de cancelamento, TITLE_ID CRML00003, Content ID IV0000-CRML00003_00-CARAMELOCANCEL01, APP_VER1.00. Executável mínimo envia uma notificação se for aberto e permanece em espera; não lê/escreve arquivos nem usa rede. Inclui512MiB de dados neutros não lidos pelo executável, para ampliar o intervalo de transferência. PKG final539885568bytes (~515MiB), SHA256218d5919e7a304fd0e33a236d603b2440d4780d105f207270379cf203b0c5712. O volume adicional é temporário e será limpo após conferir o ensaio. Tamanho não garante uma duração exata em qualquer console.

Build: OpenOrbis0.5.4/Clang18/LLD18. SELF/layout e pkg_validate passaram. Analisador real conferiu header/PARAM_SFO, título/ID/versão/categoria gd/base/size; não verifica assinatura. Sem biblioteca ou PKG de terceiros importado como conteúdo de teste. O próprio Caramelo, patches/DLC e substituição continuam bloqueados pelo instalador.

## Preparação no PS4

Usuário autorizou avançar com o teste usando homebrew próprio. API confirmou b40/idle; nova **tarefa21**, **Caramelo-Teste-Cancelamento-1.00.pkg**, concluída no armazenamento interno,539885568bytes. FTP somente leitura conferiu SHA256 igual à origem. Inspeção de metadados pela API confirmou CRML00003/1.00. Outras12 tarefas idênticas, nenhuma exclusão pendente. Nenhuma chamada de prepare/confirm/cancel de instalação pelo agente. Não houve instalação, desinstalação ou limpeza via API. Servidor temporário do PC encerrado após download/hash; instalação usa a fonte loopback do próprio console, sem depender do PC. [Evidência sanitizada](resultados/ps4-cancelamento-instalacao-preparacao.json).

## Procedimento pelo controle

1. Em Downloads, selecionar tarefa21 e pressionar **X**, que abre revisão de instalação. Quadrado diretamente na fila é exclusão do arquivo, não cancelamento de instalação.
2. Conferir Caramelo - Teste de cancelamento, CRML00003/1.00 e tamanho. Quadrado marca consentimento; direita seleciona Confirmar e instalar; X confirma.
3. Quando o painel mostrar instalação em andamento **com bytes avançando**, pressionar Quadrado para preparar cancelamento. Isso evita capturar um ID provisório de tarefa durante o registro dos serviços.
4. Conferir título/ID, direita seleciona Confirmar cancelamento; X confirma. Voltar é padrão e não cancela.
5. Manter o Caramelo aberto e informar mensagem/estado. Se tiver terminado antes de cancelar, informar: conclusão normal não valida cancelamento. Não repetir instalação nem excluir a origem antes de consultar resultado.

## Conferência após a ação do usuário

Correlacionar logs da confirmação nativa, próprio ID BGFT, progresso parcial real, stop/unregister com retorno zero, estado cancelled e busy=false, servidor de origem encerrado e arquivo íntegro/hash. Stop recusado não é cancelamento concluído: manter evidência, não operar outros IDs do sistema. Erros HTTP de conexão encerrada durante o cancelamento devem ser registrados; isoladamente não comprovam falha se a parada/desregistro da própria tarefa tiverem sido confirmados.

Conferir app/tarefa de teste no sistema e o estado dos demais dados. system_exists=false na estrutura local não é, isoladamente, uma nova consulta de inexistência no sistema depois de cancelar. Se necessário, usuário confere notificações/ícone e agente consulta os caminhos conhecidos por leitura; sem apagar sob diretórios de aplicativos. Pedir reabertura somente após a conferência da parada, para validar journal/ausência de bloqueio de interrupção. A implementação b40 limita tentativas de instalação por abertura; não inicia nova tentativa automaticamente depois de cancelar.

Após conferir cancelamento/persistência, limpar a origem21 pelo controle e conferir ausência/recuperação de espaço. Manter o PKG local até essa conferência; então remover payload/caches temporários conforme política de retenção. Não há publicação automática da fixture nem dos resultados futuros: depende de teste e aprovação explícita.

## Estados separados

| Etapa | Estado |
| --- | --- |
| Planejado | Cancelar uma instalação própria em andamento pelo controle |
| Implementado localmente | Fixture separada CRML00003/512MiB neutros; gerenciador b40 inalterado |
| Testado no computador | Build/parser, controle simulado e regressão do instalador passaram |
| Validado no console | Download21/header/SFO/hash, sem iniciar instalação |
| Testado pelo usuário | Cancelou21 pelo controle e confirmou ausência de instalação em andamento nas Notificações; retorno visual insuficiente |
| Aprovado pelo usuário | Publicação ainda não autorizada |
| Publicado | Não; oficial permanece b40 |

## Verificação final no computador

Após recompilar os executáveis de teste com o build atual, os testes de controle nativo e backend simulado do instalador passaram, incluindo confirmação separada, tarefa alterada, preservação da origem, cancelamento, stop recusado e journal de interrupção. A primeira repetição do backend usou um executável antigo e falhou somente na comparação do número de build; log preservado como cancel-fixture-installer-stale-binary.log, sem atribuir falha ao console. Nenhum código do instalador ou do gerenciador normal foi alterado neste ensaio.

## Resultado físico b40

A própria tarefa268435695 foi cancelada: estado cancelled/busy=false/erro0, stop/unregister0 e término BGFT/AppInst0. Último progresso informado76283904 de539885568bytes. Origem539885568bytes/SHA256218d5919e7a304fd0e33a236d603b2440d4780d105f207270379cf203b0c5712 intacta;12 outras linhas iguais. Usuário confirmou ausência de instalação em andamento nas Notificações. Caminhos conhecidos do título CRML00003 não foram encontrados via FTP; isso não é nova consulta AppExists. EPIPE32 em conexões encerradas foi preservado como observação, sem falha final da parada/desregistro.

A fila21 continua done: representa o download do arquivo, não a instalação cancelada. Campos transitórios de velocidade/conexões foram zerados ao reabrir; a integridade foi conferida por tamanho/hash. Log rotacionado inclui uma tentativa anterior268435693 com requests até o fim e término dos serviços, mas sem captura do estado terminal/abertura: não declarar instalação grande validada a partir disso.

Usuário relatou falta de confirmação clara e bytes estáticos. B41 local melhora resultado terminal, progresso histórico e notificação única. Manter origem21 para reteste; persistência e limpeza serão conferidas depois. Nenhuma instalação/cancelamento por API pelo agente. [Evidência](resultados/ps4-b40-cancelamento-tarefa21.json).

## Limite revelado no b41

O PS4 ainda reconheceu CRML00003 na tentativa seguinte e exibiu ícone com barra. Logo, stop/unregister0 e ausência de tarefa ativa não bastam para declarar remoção do registro do aplicativo. Cancelamento da transferência b40 continua comprovado; limpeza completa do título permanece pendente. B42 adiciona nova consulta depois de parar e mensagem específica. Não editar bancos de dados nem diretórios de aplicativos; para o teste próprio, remover manualmente apenas o ícone Caramelo - Teste de cancelamento pelo menu do PS4, preservando a origem21. Depois conferir com a consulta antes de qualquer nova instalação. [Registro](resultados/ps4-b41-titulo-residual-tarefa21.json).

## B42: distinção validada

Pré-instalação CRML00003 ausente (consulta0/present0), pós-parada da própria tarefa268435700 presente (consulta0/present1), stop/unregister0. Usuário confirmou tela de transferência encerrada/registro pendente e último progresso48,2MiB. Fonte/hash e12 outras tarefas preservados após reabrir. Diagnóstico e aviso validados; limpeza completa do título continua pendente. [Evidência](resultados/ps4-b42-registro-residual-confirmado.json).
