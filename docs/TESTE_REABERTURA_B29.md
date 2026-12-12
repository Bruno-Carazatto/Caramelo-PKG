# Retomada no HD após fechar e reabrir — b29

**Resultado físico: passou em11/12/2026. Evidência posterior ao primeiro commit b29, com publicação explicitamente aprovada pelo usuário em11/12/2026.**

O b29/0.1.28 está no GitHub no commit f5cad08d0c2c89527c26a580292ab18aa8896cdc. Nenhum código, PKG ou contexto de permissões foi alterado para este teste. O usuário reabriu o aplicativo no PS4, deixou a tarefa pausada e autorizou a verificação via rede.

## Procedimento e resultado

1. Antes do fechamento, a tarefa14 estava pausada em9109504 bytes (8,6875MiB) de100663296 bytes (96MiB), com quatro conexões e Range. O limite de velocidade temporário foi restaurado a0. A API Salvar/encerrar respondeu ok, deixou de responder e o log confirmou “main: queue saved, stopped”.
2. Após a reabertura pelo usuário, a API confirmou build29/0.1.28. O arquivo de prova pertenceu ao novo processo108, enquanto antes era102. A tarefa14 voltou paused, com o mesmo ID, nome físico e exatamente9109504 bytes. O bootstrap informou12 descritores recuperados/reservados: quatro objetos existentes mais oito novas reservas.
3. A escrita em uso foi verificada novamente. Somente a tarefa14 foi retomada; nenhuma tarefa substituta foi criada. O log confirmou **“dl 14: resuming at 9109504 of 100663296”**. Foram transferidos os91553792 bytes restantes, com quatro conexões aceitas e zero recusas. Não houve reinício em zero.
4. O arquivo final foi lido integralmente pela API:100663296 bytes e SHA256 igual à origem:

`ada123def57a634771848ec20c5847fb93bcb865daebca1c037fc5a414431e44`

O nome físico foi preservado: /mnt/ext0/ps4dm/downloads/caramelo-queue-102-1337-6.bin. A leitura do arquivo concluído da tarefa10 também manteve esse hash. O arquivo HTTPS concluído da tarefa12 manteve35149 bytes e SHA256:

`3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986`

O servidor HTTP temporário foi encerrado, a porta deixou de responder e o Caramelo permaneceu aberto. Limite de velocidade final0, tarefa14 concluída e nenhum download aguardando/executando no estado final consultado.

## Alcance e limitações

Valida uma sequência de **salvar/encerrar normalmente, reabrir com o HD conectado, verificar escrita e retomar** neste ambiente PS4 12.52/Hen Loader LP v1.0 baseado em GoldHEN2.4b18.7. Não comprova perda de energia, fechamento forçado, remoção a quente, reconexão com identidade diferente, arquivos de vários GiB ou sessões prolongadas.

O FTP recusou a leitura do queue.json/checkpoint privado (550) durante a preparação. Não foram alteradas permissões para contornar a recusa. O inode salvo não foi exportado explicitamente; a evidência é a recuperação do objeto pelo backend que valida dispositivo/inode, progresso exato, log de retomada e hash integral. Não confundir o caminho preservado com uma medição externa independente do inode.

A leitura do arquivo HTTPS antigo confirma preservação, não um novo download HTTPS ou teste de certificado inválido nesta etapa. Não foi necessário alterar código/contexto; os controles HTTPS da publicação b29 continuam registrados separadamente.

## Aprovação e evidências

| Etapa | Estado |
| --- | --- |
| Planejado | Retomada externa após fechar/reabrir |
| Implementado | Mecanismo já existente no b29, sem alteração neste teste |
| Testado no computador | Integração de reabertura passou antes do candidato b29 |
| Validado no console | Recuperação exata, retomada e hash integral passaram |
| Testado pelo usuário | Reabriu o aplicativo e deixou a tarefa pausada; agente retomou/conferiu via API |
| Aprovado para publicar nova evidência | Sim, autorização explícita posterior aos testes em11/12/2026 |
| Publicação | Commit desta atualização documental aprovada; código/PKG permanecem b29 |

[Resumo](resultados/ps4-b29-reabertura-resumo.json), [estado recuperado](resultados/ps4-b29-reabertura-state-reaberto.json), [hash final](resultados/ps4-b29-reabertura-integridade-tarefa-14.json), [estado final](resultados/ps4-b29-reabertura-state-final.json) e [log](resultados/ps4-b29-reabertura-log-final.txt). Rede/caminhos pessoais sanitizados e fila selecionada somente tarefa14. Originais e cópia binária permanecem em rascunhos-locais/b29/retomada-reabertura, fora da publicação.

## Autorização de publicação

Em11/12/2026, o usuário autorizou: “Codex, pode atualizar o nosso GitHub com esse avanço da retomada dos downloads no HD estendido após fechar e reabrir o aplicativo! Depois vamos prosseguir para o próximo passo.” A aprovação cobre esta evidência física; testes posteriores e eventuais alterações continuam dependentes de nova aprovação para publicação.
