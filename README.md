# Caramelo PKG

Repositório oficial do projeto Caramelo PKG: código, aprendizados, falhas, acertos, fontes, testes e evolução de um gerenciador de downloads para PS4 desbloqueado.

A versão atual é o **Caramelo PKG 0.1.26 b27**, com navegação nativa e teste de escrita inicial no HD estendido confirmados no PS4. Publicação autorizada pelo usuário em11 de dezembro de2026. **Escrita durante uso e downloads externos continuam pendentes.** Ambiente: PS4 12.52 com Hen Loader LP v1.0 / GoldHEN 2.4b18.7; imagem pixelada conhecida, polimento adiado.

<img src="assets/brand/logo.png" alt="Logo Caramelo PKG fornecida pelo usuário" width="140">

## Consulte a memória do projeto

| Preciso consultar | Documento |
| --- | --- |
| O que funciona e o que falta | [Estado atual](docs/ESTADO_ATUAL.md) |
| Cada versão, inclusive falhas | [Histórico b1–b27](docs/versoes/INDICE.md) |
| Mudanças em ordem de versão | [Changelog](CHANGELOG.md) |
| Erros conhecidos e regressões | [Catálogo de erros](docs/ERROS_E_REGRESSOES.md) |
| O que aprendemos | [Aprendizados](docs/APRENDIZADOS.md) |
| Links e consultas técnicas | [Fontes](docs/FONTES.md) |
| Evidências e relato completo | [Validação](docs/VALIDACAO.md) e [relatórios](docs/resultados/README.md) |
| Como atualizar este repositório | [Política de aprovação](docs/POLITICA_DE_ATUALIZACOES.md) |
| Como compilar e testar | [Compilação](docs/COMPILACAO.md) e [teste no PS4](docs/TESTE_PS4.md) |

[Índice completo da documentação](docs/INDICE.md).

## Estado da ferramenta

Downloads HTTP/HTTPS, quatro conexões simultâneas nos testes, pausa/retomada, recuperação após reabrir, espaço livre, metadados e operações básicas de arquivos foram validados. A integridade dos arquivos foi conferida por SHA-256, e um certificado inválido foi recusado.

A partir do b19, o aplicativo desenha a interface na própria TV e lê o DualShock 4. A página de rede continua disponível, e o botão “Enviar lista ao PS4” acrescenta os links do navegador ao catálogo persistido no console. O teclado próprio permite adicionar URLs na TV; adicionar um link exige confirmação separada para iniciar o download.

A navegação física do b19 foi confirmada pelo usuário. Os testes nativos de teclado, início de download e pausa/retomada passaram no computador com adaptadores simulados; não há confirmação de reteste completo dessas operações no console após a integração gráfica. A lista de arquivos baixados não equivale a uma lista de PKGs instalados.

O b27 criou, gravou, sincronizou, leu/comparou e removeu um arquivo exclusivo no HD durante a inicialização. Usou IDs originais com visão global temporária e restaurou o contexto antes da seleção do perfil de execução. O perfil1 e a enumeração de168CAs passaram depois. Isso não é confirmação de novo download HTTPS nem de escrita durante uso.

**Próxima etapa:** escrita com o aplicativo em execução e download real no HD, mantendo o contexto funcional interno/TLS. Aberturas relativas continuam recusadas nos testes; o contêiner privado e sua subpasta são preparados pelo proprietário em fases distintas. O HD ausente é indicado como não detectado ao abrir. Extração, instalação de PKGs e segundo plano continuam pendentes. [Resultado, limites e aprovação b27](docs/versoes/b27.md).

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

Derivado de [jpemendonca/PS5-Download-Manager](https://github.com/jpemendonca/PS5-Download-Manager), sob [GPL-3.0](LICENSE). Consulte as [atribuições de terceiros](docs/THIRD_PARTY.md). As fotografias possuem fontes e direitos próprios. Este repositório contém o código e a memória técnica; os PKGs de teste e referências binárias locais não foram publicados como releases.
