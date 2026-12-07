# Caramelo PKG

Repositório oficial do projeto Caramelo PKG: código, aprendizados, falhas, acertos, fontes, testes e evolução de um gerenciador de downloads para PS4 desbloqueado.

A linha de base é o **PS4 Download Manager 0.1.16 b17**, validado em PS4 12.52 com Hen Loader LP v1.0 / GoldHEN 2.4b18.7. O nome técnico dos executáveis históricos foi preservado. A importação inicial foi solicitada pelo responsável pelo projeto; futuras publicações exigem seus testes e aprovação explícita.

## Consulte a memória do projeto

| Preciso consultar | Documento |
| --- | --- |
| O que funciona e o que falta | [Estado atual](docs/ESTADO_ATUAL.md) |
| Cada versão, inclusive falhas | [Histórico b1–b17](docs/versoes/INDICE.md) |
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

A interface no próprio PS4 é a próxima etapa e aguarda a imagem de referência do usuário. USB, extração, instalação de outros PKGs e execução em segundo plano continuam no roteiro. O aplicativo atual serve a página pela rede e ainda não apresenta interface na TV.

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
