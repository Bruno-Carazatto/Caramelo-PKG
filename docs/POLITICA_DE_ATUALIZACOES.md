# Política de atualizações

## Regra vigente — 18/12/2026

Publicar código/documentação aprovados no Git é separado de publicar PKG. Antes de criar/publicar uma Release (inclusive rascunho remoto ou anexos), perguntar se o usuário autoriza, com versão/arquivos concretos preparados. Autorização de atualizar GitHub, teste ou instalação do PKG não libera upload de binários. B51 foi aprovado para Git sem Release. Preservar PKG/fonte/checksums locais do b51; última Release permanece b50. Autorizações antigas abaixo são históricas e não liberam futuras Releases.


O repositório oficial só será atualizado depois que Bruno testar as alterações e aprová-las explicitamente. Esta regra abrange código, documentação, resultados, histórico e releases futuros. A importação inicial está autorizada pelo pedido de criação do repositório; não constitui aprovação automática das próximas versões.

## Fluxo

1. Preparar a alteração e as notas localmente.
2. Executar os testes adequados e informar também falhas e limitações.
3. Entregar o PKG ou resultado concreto para teste do usuário.
4. Registrar a resposta do usuário e a versão exata que ele testou.
5. Aguardar sua aprovação explícita para atualizar o repositório.
6. Só então consolidar documentação e publicar o commit correspondente.

Não há publicação automática. Um teste do agente ou uma instalação feita pelo usuário não deve ser registrado como aprovação de release. Rascunhos locais não devem virar branches remotas, PRs ou releases antes da aprovação.

## Registro de aprovação

Para cada atualização, usar o [modelo de versão](modelos/VERSAO.md) e preencher quem testou, o que foi aprovado, a versão/artefato, o registro da aprovação e a referência ao commit publicado. Se não houver aprovação, o campo permanece pendente.

## Histórico inicial

Os registros b1–b17 são uma reconstrução dos documentos e testes existentes. O pedido atual autoriza sua inclusão inicial, com os resultados e as falhas tal como registrados. Não existe uma aprovação de lançamento individual documentada para cada build antigo, e não foram fabricados commits retroativos.
