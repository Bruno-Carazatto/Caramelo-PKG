# Próximos passos após o b43

## Atualização após b44 aprovado

O ciclo próprio acima de4GiB foi concluído no b43 e publicado; a clareza das ações foi testada/aprovada no b44, incluindo revisão/Voltar e exclusão interna24 persistente. As pendências anteriores abaixo são históricas.

Próximo passo recomendado: completar PKGs Baixados como biblioteca dos pacotes gerenciados pelo Caramelo, com tarefa, tamanho, estado e acesso às ações nomeadas. Aplicativos instalados exigem catálogo próprio e não devem ser inferidos da presença de um .pkg. Implementação futura local e novo teste/aprovação antes de publicar.

Restam telas/configurações e fontes, catálogo de instalados, legibilidade/resolução, seleção de destinos quando suportada/USB, extração, cenários de erro de rede/espaço e uso prolongado/segundo plano. Atualizações/DLC/substituição precisam de escopo e ensaios próprios; não são liberados por esta aprovação.

Estado confirmado: download interno/HD, múltiplas conexões, pausa/retomada, recuperação externa entre aberturas, teste5GiB/hash, instalação de homebrew próprio pela web/controle e limpeza interna/externa no alcance das evidências. B40 e sua primeira Release publicados; b43 testado e aprovado para publicação/Release com remoção específica do teste; nenhuma promessa de compatibilidade integral fora do ambiente registrado.

| Ordem | Etapa | Critério de conclusão |
| --- | --- | --- |
| Concluído no alcance b43 | Cancelamento e remoção separada do teste | Stop/unregister encerraram transferência; AppUnInstall confirmou remoção de CRML00003, ícone ausente pelo usuário e origem21/hash/fila preservados após reabrir |
| 2 | Fluxo completo e pacotes maiores | Progresso/erros/reabertura, título novo próprio e arquivos maiores; download5GiB não equivale a instalar PKG grande |
| 3 | Telas e navegação | Completar catálogos de baixados/instalados e configurações, links/fontes, operações de arquivo restantes pelo controle, legibilidade/resolução e testes físicos das ações |
| 4 | Destinos e USB | Seleção explícita de destino de instalação quando suportada, pendrive exFAT/FAT32, capacidade e limpeza no alcance das permissões reais |
| 5 | Extração | Integrar arquivos compactados e extração no console, com progresso, erros e espaço necessário |
| 6 | Robustez e distribuição | Rede/falta de espaço, uso prolongado, interrupções, comportamento em segundo plano/repouso; notas, fontes e hashes por Release aprovada |

O ensaio adicional da fixture própria CRML00003/1.00,539885568bytes (514,9MiB), foi concluído no b43 e sua documentação aprovada: confirmação pelo controle, transferência completa, app.pkg no HD/origem com hashes idênticos, abertura/notificação e preservação após reabrir. [Evidências](TESTE_INSTALACAO_COMPLETA_B43.md). Arquivo e tarefa21 permanecem preservados, sem limpeza autorizada.

O ensaio posterior acima de4GiB também foi concluído no mesmo b43 e aprovado: fixture própria CRML00004/1.00,5375524864bytes, com transferência/instalação/hash integral, abertura/notificação e preservação após reabrir. [Resultado](TESTE_PKG_ACIMA_4GIB.md).

Próxima etapa recomendada: deixar inequívocas as ações de baixar, instalar e excluir pelo controle, incluindo foco da lista, rótulos e confirmação; depois concluir telas/configurações. A exclusão da origem22 seguida de instalação21 mostrou uma necessidade de clareza de fluxo, sem comprovar falha do instalador. Preparar melhoria local e roteiro sem alterar credenciais, TLS, fonte21/23 ou remover aplicativos. Publicar esse próximo ajuste somente após novo teste/aprovação.

Atualizações/DLC/substituição permanecem bloqueados; definir o alcance antes de implementá-los. Perda de energia e remoção a quente não são garantidas. Cada mudança futura deve continuar local até teste e aprovação explícita do usuário; esta lista não autoriza publicação automática nem presume funcionalidades validadas.


## Próximo ensaio escolhido localmente

Após o usuário pedir o que falta e prosseguir com a etapa recomendada, iniciada preparação de fixture própria CRML00004/1.00 acima de4GiB. PKG5375524864bytes, executável só de notificação e5GiB de dados neutros. Empacotador original falhou no espaço da tabela PlayGo; rebuild isolado com correção de reserva gerou pacote que passou no validador original e parser local. Tarefa22 adicionada para transferência/checagem antes de instalação pelo controle. Gerenciador b43 e origem21 preservados, sem publicação de alterações futuras. [Roteiro local e limites](TESTE_PKG_ACIMA_4GIB.md).


## Ensaio grande concluído localmente

Fixture própria5375524864bytes da tarefa23 instalada/consultada/hash completo no HD, abertura/notificação e preservação integral da origem/instalado após reabrir confirmadas. Fila14 linhas intacta. Etapa nova ainda aguarda aprovação de publicação. Próximo foco recomendado: tornar mais claras as ações de download, instalação e exclusão no console e concluir telas/configurações, mantendo os limites de segurança e as origens21/23. Não iniciar limpeza ou publicar automaticamente. [Resultado](resultados/ps4-tarefa23-abertura-reabertura-acima4gib.json).


## Aprovação da etapa23 e sequência

Publicação do ciclo23 autorizada expressamente pelo usuário. Preparação futura de clareza das ações/telas autorizada localmente, sem aprovação automática de publicação. Pacotes21/23 preservados; seleção explícita do destino, USB, extração, atualizações/DLC/substituição e demais testes de robustez continuam no planejamento.
