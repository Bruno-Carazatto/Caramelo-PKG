# Caramelo PKG

**Versão aprovada atual: Caramelo PKG 0.1.43/b44.** Na fila, X abre ações nomeadas: Instalar no PS4, Excluir arquivo baixado e Voltar à fila. Usuário testou revisão/Voltar sem instalar e exclusão da cópia interna24 pelo controle; após reabrir, arquivo/tarefa24 ausentes e14 outras linhas idênticas, com origens21/23 presentes. [Resultado e limites](docs/versoes/b44.md). Histórico abaixo preserva o alcance dos ensaios anteriores; instalação nova/exclusão externa pelo novo menu não foram repetidas no b44.

Repositório oficial do projeto Caramelo PKG: código, aprendizados, falhas, acertos, fontes, testes e evolução de um gerenciador de downloads para PS4 desbloqueado.

A versão atual aprovada é o **Caramelo PKG 0.1.42 b43**. Cancelamento da transferência e remoção do aplicativo de teste são ações separadas: o próprio CRML00003 foi removido pelo controle com confirmação específica, consulta posterior indicou título ausente e o usuário confirmou que o ícone desapareceu. Após reabrir, o PKG da tarefa21 manteve tamanho e SHA-256, as outras12 tarefas ficaram intactas e não houve repetição automática nos logs. Histórico das falhas b41–b42 preservado. Publicação e Release autorizadas em12/12/2026. Ambiente PS4 12.52/Hen Loader LP v1.0 baseado em GoldHEN2.4b18.7; imagem pixelada conhecida.

**Instalação completa adicional validada no mesmo b43:** homebrew próprio CRML00003/1.00 de514,9MiB instalado pelo controle no HD estendido, app.pkg e origem21 com SHA-256 idênticos, abertura/notificação confirmadas pelo usuário e ambos preservados após reabrir. Todas13 linhas da fila intactas. Evidências publicadas após nova aprovação, sem alterar o PKG da Release. [Resultados](docs/TESTE_INSTALACAO_COMPLETA_B43.md).

**Instalação acima de4GiB validada no mesmo b43:** fixture própria CRML00004/1.00 da tarefa23,5375524864bytes, instalada pelo controle no HD estendido. App.pkg e origem23 relidos integralmente com SHA-256 idêntico após reabrir; usuário confirmou abertura/notificação,14 linhas da fila intactas e nenhuma repetição automática observada. Preparação, falha do empacotador e recuperação da origem22 preservadas no [registro aprovado](docs/TESTE_PKG_ACIMA_4GIB.md). Código executável do gerenciador e anexos da Release mantidos.

**Downloads:** [Releases do Caramelo PKG](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases). Distribuição de PKG próprio com notas, fonte correspondente e SHA256. Releases são publicadas somente após teste e aprovação; consulte o estado real dos anexos na página da versão.

<img src="assets/brand/logo.png" alt="Logo Caramelo PKG fornecida pelo usuário" width="140">

## Consulte a memória do projeto

| Preciso consultar | Documento |
| --- | --- |
| O que funciona e o que falta | [Estado atual](docs/ESTADO_ATUAL.md) |
| Cada versão, inclusive falhas | [Histórico b1–b43](docs/versoes/INDICE.md) |
| Mudanças em ordem de versão | [Changelog](CHANGELOG.md) |
| Erros conhecidos e regressões | [Catálogo de erros](docs/ERROS_E_REGRESSOES.md) |
| O que aprendemos | [Aprendizados](docs/APRENDIZADOS.md) |
| Links e consultas técnicas | [Fontes](docs/FONTES.md) |
| Evidências e relato completo | [Validação](docs/VALIDACAO.md) e [relatórios](docs/resultados/README.md) |
| Como atualizar este repositório | [Política de aprovação](docs/POLITICA_DE_ATUALIZACOES.md) |
| Como compilar e testar | [Compilação](docs/COMPILACAO.md) e [teste no PS4](docs/TESTE_PS4.md) |

[Índice completo da documentação](docs/INDICE.md).

## Estado da ferramenta

No armazenamento interno, downloads HTTP/HTTPS, quatro conexões simultâneas nos testes, pausa/retomada, recuperação após reabrir, espaço livre, metadados e operações básicas de arquivos foram validados. A integridade dos arquivos foi conferida por SHA-256, e um certificado inválido foi recusado.

A partir do b19, o aplicativo desenha a interface na própria TV e lê o DualShock 4. A página de rede continua disponível, e o botão “Enviar lista ao PS4” acrescenta os links do navegador ao catálogo persistido no console. O teclado próprio permite adicionar URLs na TV; adicionar um link exige confirmação separada para iniciar o download.

A navegação física do b19 foi confirmada pelo usuário. Os testes nativos de teclado, início de download e pausa/retomada passaram no computador com adaptadores simulados; não há confirmação de reteste completo dessas operações no console após a integração gráfica. A lista de arquivos baixados não equivale a uma lista de PKGs instalados.

O b31 preserva descritores de arquivos privados do HD preparados antes de restaurar o contexto do aplicativo. O motor normal recebe esses descritores, com múltiplas conexões, controle de espaço e checkpoints. Não há troca de contexto durante downloads, montagem de volumes ou liberação dos diretórios de jogos/sistema. Os nomes solicitados são exibidos na fila; o nome físico gerado é informado separadamente. Concluídos não são reciclados. A ação Excluir arquivo do HD atua somente sobre concluídos ainda conhecidos na fila: libera conteúdo/sincroniza agora e conclui unlink do nome ao reabrir, com validação de identidade. Reservas vazias/parciais sem referência e renomeação externa continuam pendentes.

A retomada externa entre aberturas foi confirmada no mesmo b29:9109504 bytes recuperados,96MiB final/hash correto e preservação de concluídos. [Procedimento e limites](docs/TESTE_REABERTURA_B29.md). Não comprova interrupção de energia nem remoção a quente.

O teste b31 confirmou exclusão das tarefas15 e16, incluindo o arquivo de5GiB: conteúdo, nome e recuperação do espaço. A falha b30 (conteúdo liberado, unlink pendente) foi preservada no histórico. A conferência por descriptor evita depender de lstat, que retornou ENOSYS/78 no diagnóstico físico. [Evidências e limites b31](docs/versoes/b31.md).

**Exclusão do PKG pelo controle validada no armazenamento interno e HD estendido.** Cancelamento físico da transferência e remoção separada do próprio teste também foram validados no alcance do b43. Em Downloads, L2 abre revisão exclusiva para remover o aplicativo CRML00003, instalado ou incompleto, mantendo o arquivo baixado. Essa ação não é um desinstalador genérico. Não há repetição automática nem substituição de títulos. Extração, atualizações/DLC, instalação de outros pacotes grandes e segundo plano continuam pendentes. A instalação completa dessa fixture de514,9MiB, a partir da tarefa21 preservada, também foi validada com abertura pelo usuário; o ensaio posterior acima de4GiB está registrado separadamente.

## Regra de publicação

**O usuário testa e aprova antes de qualquer atualização futura no GitHub.** Teste do agente, compilação aprovada ou pedido para continuar não substituem essa aprovação. Desenvolvimento e notas pendentes ficam locais até a autorização correspondente. Não há publicação automática.

Os registros anteriores ao primeiro commit são retrospectivos e preservam também os resultados negativos. Não foram fabricados commits nem aprovações retroativas. Os relatórios públicos tiveram rede e caminhos pessoais sanitizados.

## Comitê caramelo de qualidade

<table>
<tr><td><img src="assets/caramelos/caramelo-01.jpg" alt="Cão caramelo atento" width="260"></td><td><img src="assets/caramelos/caramelo-02.jpeg" alt="Cão caramelo observando" width="260"></td><td><img src="assets/caramelos/caramelo-03.jpg" alt="Cão caramelo sorrindo" width="260"></td></tr>
<tr><td>“Compilou. Agora testa no PS4.”</td><td>“Era só uma alteração pequena…”</td><td>“Sem teste e aprovação, sem publicação.”</td></tr>
</table>

Sátira do nosso processo de desenvolvimento. [Fontes e créditos das três fotografias](assets/caramelos/CREDITOS.md).

## Código e licenças

Derivado de [jpemendonca/PS5-Download-Manager](https://github.com/jpemendonca/PS5-Download-Manager), sob [GPL-3.0](LICENSE). Consulte as [atribuições de terceiros](docs/THIRD_PARTY.md). As fotografias possuem fontes e direitos próprios. Este repositório contém o código e a memória técnica; PKGs próprios aprovados são distribuídos em Releases com fonte correspondente e hashes. PKGs de terceiros e referências binárias locais não são publicados.
