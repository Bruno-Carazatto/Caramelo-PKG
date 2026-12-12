# Estado atual e próximos passos

**Versão aprovada:0.1.36/b37**, publicação autorizada em12/12/2026. [Exclusão nativa e limites](versoes/b37.md). Ambiente físico: PS4 12.52, Hen Loader LP v1.0 baseado em GoldHEN2.4b18.7. TITLE_ID PSDM00004 preservado, APP_VER0.46. Referências de builds anteriores abaixo são evidências no alcance de cada ensaio, sem prometer reteste integral em todo build.

| Área | Estado e evidência |
| --- | --- |
| Instalar/abrir o Caramelo | Usuário instalou/reabriu até b37; versão confirmada pela API |
| Interface na TV e DualShock4 | Navegação confirmada no b19; vídeo/controle sem erro diagnóstico nos testes b36. Imagem pixelada conhecida, polimento adiado |
| Downloads HTTP simultâneos | B31:5GiB no HD, quatro conexões, SHA256 integral correto |
| HTTPS interno/externo | B29: certificado estrito e hashes corretos; não implica segundo plano/repouso |
| Pausa/retomada entre aberturas | B29 externo96MiB/checkpoint/hash validado; interno validado antes do b19 |
| Espaço, escrita e HD estendido | B31/B35: capacidade e escrita preservadas, arquivos privados por descritor, sem troca de contexto durante uso |
| Limpeza de concluídos no HD | Conteúdo liberado em uso, nome removido na próxima abertura. Tarefas15/16,17 e18 confirmadas; nenhuma exclusão pendente no fim do ensaio35 |
| Instalação de aplicativo base próprio | B35 pela web e b36 pelo controle: BGFT6619136bytes, AppExists, app.pkg instalado no HD/hash e abertura/notificação confirmadas pelo usuário |
| Confirmação/progresso de instalação | Web/API e interface pelo controle implementadas; b36 registrou revisão, consentimento, confirmação e abertura do acompanhamento |
| Destino de instalação | O sistema escolheu o HD, arquivo encontrado em /mnt/ext0/user/app/CRML00002/app.pkg; seleção explícita pelo Caramelo não implementada |
| Atualizações, DLC e substituição | Bloqueados; título já instalado e próprio Caramelo recusados. Sem desinstalação automática |
| Instalação de pacotes grandes | Não validada; download5GiB não equivale a instalar PKG grande |
| Cancelamento/interrupção da instalação | Cenários simulados passaram; tarefas físicas que falharam foram paradas/desregistradas. Cancelamento de transferência bem-sucedida em uso e recuperação automática ainda não validados |
| Operações de arquivos | API validadas antes do b19, regressões locais passaram; nativo inclui exclusão de concluídos no HD pelo controle (b37) |
| Catálogo/teclado nativos | Implementados; testes locais e navegação geral no PS4. Não há validação física detalhada de todas as ações |
| Pendrive/exFAT/FAT32 e extração | Pendentes |
| Segundo plano, repouso e uso prolongado | Pendentes, sem garantia contra remoção a quente/perda de energia |

## Ciclo b35 concluído e aprovado

Tarefa17 reutilizou o homebrew próprio CRML00001/1.00,6619136bytes. SHA256 da origem e do app.pkg instalado:57e14b3c3c4d5a1aa6cfe31292da715561bc24ea920dc83c8a9c7c2a466f4b89. O sistema reconheceu o título, e o usuário abriu e confirmou a notificação. Limpeza da origem devolveu6676480bytes durante o uso; após reabrir, novo log confirmou unlink/stage=complete/errno0, tarefa17 ausente e nenhuma exclusão pendente. Outras13 linhas idênticas. Aplicativo instalado preservado, não desinstalado. [Instalação](resultados/ps4-b35-instalacao-sucesso-sistema.json), [limpeza](resultados/ps4-b35-limpeza-tarefa17.json).

## Falhas preservadas

[B33](versoes/b33.md): registro passou, BGFT0x80431064 sem bytes observados; própria tarefa parada/desregistrada. [B34](versoes/b34.md): flags0x6→0x2 e GET medidos; rota recusada404/BGFT0x80991404. [B35](versoes/b35.md): /package.pkg com query89/116bytes reconhecida,200/206 e Range passaram; send32 em leitores parciais observado, sem erro final do BGFT. Alvos/errno não registrados nos builds anteriores não foram inventados retroativamente. Histórico b33/b34 incluído na publicação autorizada b35, sem atribuir sucesso aos builds que falharam.

## Limites de implementação

Apenas aplicativos base novos; uma tentativa confirmada por abertura. A assinatura/autenticidade não é validada pelo analisador de metadados. Fonte de instalação loopback com rota fixa e Range; a origem fica reservada até o encerramento normal depois do sucesso. Journal indica interrupção e requer conferência manual no PS4, sem operar automaticamente IDs antigos. Oito novas reservas por HD por abertura e nomes físicos gerados permanecem. Não alterar cwd/root/credenciais após iniciar workers; preservar contexto de escrita/TLS.

## Ciclo b36 pelo controle concluído e aprovado

Tarefa18: homebrew próprio CRML00002/1.00,6619136bytes. Usuário revisou/confirmou pelo controle; logs registram revisão/descarte, novo consentimento e confirmação aceita, sem POST de prepare/confirm pelo agente. BGFT concluiu e o app.pkg em /mnt/ext0/user/app/CRML00002 retornou SHA25622e325891942e83bb93e1ad1d78e7ca77f787ebe2d671e740fbbfb2ede1bf65a, igual à origem. Usuário abriu e confirmou a notificação. Limpeza18 liberou6676480bytes e, após reabrir, confirmou unlink/stage=complete/errno0, tarefa ausente e nenhuma exclusão pendente. Outras13 linhas idênticas, aplicativo instalado preservado/hash conferido depois do unlink. [Instalação](resultados/ps4-b36-instalacao-pelo-controle.json), [limpeza](resultados/ps4-b36-limpeza-tarefa18.json).

## Próxima etapa a escolher

Exclusão pelo controle concluída no b37. Recomenda-se completar a exclusão de PKGs do armazenamento interno pelo controle; escolha e implementação ainda pendentes. Cancelamento físico, instalação de pacotes grandes e demais pendências da tabela permanecem fora da evidência.

## B37 aprovado

[Exclusão nativa do pacote no HD](versoes/b37.md): Downloads/Quadrado abre revisão, exige consentimento e confirmação; backend reconfere identidade e preserva o aplicativo instalado. Mostra a distinção entre conteúdo liberado e nome removido só ao reabrir. Testes locais do controle e backend real passaram; cópia19 de teste preparada no HD e hash conferido no PS4; exclusão19 pelo controle e remoção do nome após reabrir confirmadas; outras13 tarefas e aplicativo instalado/hash preservados. Exclusão interna pelo controle ainda não integrada. B37 aprovado para publicação em12/12/2026.
