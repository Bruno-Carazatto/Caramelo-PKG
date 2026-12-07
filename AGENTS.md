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

Depois dessa publicação, a próxima etapa autorizada é armazenamento externo. O usuário especificou HD configurado como armazenamento estendido do PS4. Consultar montagens e permissões reais antes de escolher caminhos; manter os dados gerenciados pelo sistema isolados dos diretórios do aplicativo. As alterações dessa nova etapa ainda não têm aprovação para publicação. Preservar TITLE_ID e o contexto funcional de permissões/TLS/escrita, salvo justificativa técnica revisável.

## Fontes e evidências

Consultar docs/INDICE.md, docs/versoes/INDICE.md e docs/ERROS_E_REGRESSOES.md antes de repetir uma investigação. Registrar versão, ambiente, sintoma, hipótese, mudança, resultado, regressão, evidência e referência. Não inventar commits ou datas para o histórico anterior à criação do Git.

Na publicação pública, retirar tokens, cookies, credenciais, caminhos pessoais e endereços reais da rede de teste. Preservar valores técnicos e hashes, indicando a sanitização. Manter licenças e atribuições de terceiros. Não publicar PKGs de terceiros ou bibliotecas proprietárias.

## Cópia pública

Este checkout contém a linha de base e as evidências sanitizadas. Mantenha rascunhos e dados locais fora do histórico oficial até teste e aprovação do usuário. O preparador de snapshots não executa Git ou publicação.
