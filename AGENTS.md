# Instruções do projeto Caramelo PKG

## Publicação condicionada à aprovação

O usuário determinou em 7 de dezembro de 2026 que o repositório oficial só receba atualizações depois que ele próprio testar as alterações e aprová-las explicitamente.

- É permitido desenvolver, compilar, testar e preparar rascunhos localmente dentro do pedido atual.
- Não fazer commits de atualização oficial, push, PR, release, edição remota de documentação ou registro remoto de resultados sem teste do usuário e aprovação explícita das alterações correspondentes.
- Testes do agente no computador ou via API do PS4 não substituem teste e aprovação do usuário.
- Instalar um PKG, pedir para testar ou dizer “vamos prosseguir” não equivale, isoladamente, a autorizar publicação de uma nova versão.
- Antes de solicitar aprovação para publicar, deixar o resultado concreto pronto: alterações, versão, resultados, falhas, riscos conhecidos e documentação correspondente.
- Registrar separadamente: planejado, implementado localmente, testado no computador, validado no console, testado pelo usuário, aprovado pelo usuário e publicado.
- Preservar falhas e regressões históricas. Não apresentar uma hipótese como causa comprovada nem compilação bem-sucedida como execução confirmada no PS4.
- A criação e a importação inicial do repositório foram expressamente solicitadas pelo usuário em 7 de dezembro de 2026. Essa autorização inicial não libera futuras atualizações.

## Escopo e aprovação mais recentes

O usuário testou a navegação nativa do build 0.1.18/b19 no PS4 e autorizou expressamente a atualização oficial em 7 de dezembro de 2026: “Codex deu certo, conseguimos navegar no nosso ps4. Tivemos um grande avanço, pode fazer a atualização no nosso git!”. A imagem pixelada foi relatada e o usuário adiou seu polimento. Não registrar teste de todas as operações nativas como concluído a partir dessa confirmação geral de navegação.

Depois dessa publicação, a próxima etapa autorizada é armazenamento externo. O usuário especificou HD configurado como armazenamento estendido do PS4. Consultar montagens e permissões reais antes de escolher caminhos; manter os dados gerenciados pelo sistema isolados dos diretórios do aplicativo. Em 8 de dezembro de 2026, após testar o b23 e confirmar leitura de capacidade do HD estendido, o usuário autorizou: “Codex, pode atualizar o nosso git, depois da atualização no git, vamos para o próximo passo!”. A autorização cobre o código diagnóstico até 0.1.22/b23 e o registro das falhas b20–b22. Escrita/download externo continuam não validados e bloqueados pela alternativa de descritor preservado. Alterações posteriores ao b23 ainda exigem novo teste e aprovação para publicação. Em 11 de dezembro de 2026, após a consulta do b27 confirmar escrita/leitura/comparação/limpeza do arquivo inicial no HD, o usuário autorizou: “Codex, vamos atualizar o nosso git pois tivemos um avanço! e logo em seguida vamos prosseguir para liberar a escrita durante o uso e testar um download real no HD estendido.” Esta autorização cobre o estado 0.1.26/b27 e o histórico b24–b26. Não equivale a validação de escrita em execução ou download externo. Alterações posteriores ao b27 continuam dependentes de teste e aprovação próprios. Em 11 de dezembro de 2026, após o teste b28 confirmar escrita durante o uso, download externo de16MiB com SHA-256 correto e controle HTTPS interno, o usuário autorizou: “Codex, pode atualizar o nosso GitHub com esse avanço do b28! Depois vamos prosseguir para liberar o HD estendido como destino na fila normal de downloads, sem o limite experimental de 64 MiB.” A aprovação cobre o b28 experimental; fila normal externa e alterações posteriores ainda exigem novo teste e aprovação para publicação. Em 11 de dezembro de 2026, após os testes b29 no PS4 de HTTP externo96MiB/hash, quatro conexões, pausa/retomada na mesma abertura e HTTPS interno/externo/hash, o usuário autorizou: “Codex, pode atualizar o nosso GitHub com esse avanço do b29! Depois vamos prosseguir para testar a retomada dos downloads no HD estendido após fechar e reabrir o aplicativo.” A aprovação cobre 0.1.28/b29 e suas evidências já apresentadas. Não valida recuperação externa após fechar/reabrir; essa é a próxima etapa autorizada e seus resultados/ajustes posteriores exigem nova aprovação antes de publicar. Após o usuário reabrir o aplicativo e o teste confirmar recuperação de9109504 bytes, retomada dos96MiB/hash e preservação de concluídos, em11 de dezembro de2026 ele autorizou: “Codex, pode atualizar o nosso GitHub com esse avanço da retomada dos downloads no HD estendido após fechar e reabrir o aplicativo! Depois vamos prosseguir para o próximo passo.” A autorização cobre publicar essa evidência de reabertura do mesmo b29, sem alteração de código. Não valida desligamento forçado, perda de energia, remoção a quente, arquivos de vários GiB ou ajustes futuros. Preservar TITLE_ID e o contexto funcional de permissões/TLS/escrita, salvo justificativa técnica revisável.

## Fontes e evidências

Consultar docs/INDICE.md, docs/versoes/INDICE.md e docs/ERROS_E_REGRESSOES.md antes de repetir uma investigação. Registrar versão, ambiente, sintoma, hipótese, mudança, resultado, regressão, evidência e referência. Não inventar commits ou datas para o histórico anterior à criação do Git.

Na publicação pública, retirar tokens, cookies, credenciais, caminhos pessoais e endereços reais da rede de teste. Preservar valores técnicos e hashes, indicando a sanitização. Manter licenças e atribuições de terceiros. Não publicar PKGs de terceiros ou bibliotecas proprietárias.

## Cópia pública

Este checkout contém a linha de base e as evidências sanitizadas. Mantenha rascunhos e dados locais fora do histórico oficial até teste e aprovação do usuário. O preparador de snapshots não executa Git ou publicação.
