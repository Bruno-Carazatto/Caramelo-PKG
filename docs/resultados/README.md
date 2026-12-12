# Evidências dos testes

Os arquivos JSON registram respostas da API, requisições de origem, resultados de FTP, contagens de bytes e hashes. Foram coletados durante a investigação b8–b17; não são testes refeitos na criação deste repositório.

A cópia pública é sanitizada: endereços da rede local foram substituídos por endereços de exemplo e caminhos pessoais por caminhos genéricos. Status, tamanhos, erros, nomes dos arquivos de teste e hashes foram preservados. Os registros locais originais permanecem no espaço de trabalho.

Os relatórios de falha são parte do histórico, inclusive erros TLS intencionais e tentativas que não resolveram o problema. Consulte a versão e o resultado esperado antes de interpretar um campo failed. A evidência não substitui aprovação explícita do usuário para uma nova publicação.

## Atualização b19

- `b19-aprovacao.json`: relato, limitação visual e autorização explícita do usuário para esta atualização.
- `ps4-b19-native-ui.json`: diagnóstico de vídeo/controle consultado na API do console, sem endereços ou fila de downloads.
- `b19-estudo-metadados.json` e `b19-estudo-payload.json`: identidades, hashes e evidências selecionadas das referências; nenhum pacote ou módulo de terceiros foi incorporado.


Evidências b20–b23 incorporadas na publicação autorizada em 8/12/2026. Rede e caminhos pessoais são sanitizados na cópia pública; bytes, erros e contadores técnicos preservados. A leitura do HD no b23 não valida escrita externa.


B24–b27 incorporados na publicação autorizada em11/12/2026. B27 confirma somente IO inicial sob visão global temporária, com restauração e controles internos posteriores. Dados de rede e caminhos pessoais sanitizados na cópia pública.


Evidências b28 incorporadas na publicação autorizada em11/12/2026, com rede/caminhos sanitizados. Incluem prova de SHA256 do HTTP externo16MiB e controle HTTPS interno. Cópias binárias/arquivos de origem de teste não foram publicadas. Limites do backend experimental preservados no registro de versão.


B29: evidências físicas coletadas em11/12/2026, incluídas nesta atualização b29 autorizada em11/12/2026. Resumo em ps4-b29-resumo-testes.json. Rede e caminhos sanitizados, fila selecionada somente tarefas10–13; originais em rascunhos-locais/b29/confirmacao-console. Nenhum arquivo binário de teste foi incorporado.


Evidências adicionais ps4-b29-reabertura-*: recuperação entre aberturas, checkpoint exato e96MiB/hash no mesmo b29. Publicação adicional autorizada em11/12/2026. Código/PKG não alterados, payloads binários não incluídos. FTP550 preservado como limite de observação; não registra inode explicitamente exportado nem remoção a quente como validada.


Evidências b30–b31 incorporadas na atualização b31 autorizada em12/12/2026: falha de unlink do b30 preservada, lstat ENOSYS/78 observado no b31,5GiB/hash e limpeza completa confirmados. Histórico parcial mantém seu estado da época; a aprovação vigente está em b31-aprovacao.json. Rede/caminhos sanitizados, nenhuma cópia binária grande ou URL assinada privada incluída.
