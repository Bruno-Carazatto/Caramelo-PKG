# Caramelo PKG

Repositório oficial do projeto Caramelo PKG: código, aprendizados, falhas, acertos, fontes, testes e evolução de um gerenciador de downloads para PS4 desbloqueado.

A versão atual é o **Caramelo PKG 0.1.22 b23**, com navegação nativa no PS4 e consulta de capacidade do HD estendido confirmadas pelo usuário. Publicação autorizada em 8 de dezembro de 2026. Ambiente de campo: PS4 12.52 com Hen Loader LP v1.0 / GoldHEN 2.4b18.7. **Escrita e downloads no HD estendido ainda não estão liberados.** A imagem pixelada conhecida continua com polimento adiado. Os artefatos históricos preservam o nome PS4 Download Manager.

<img src="assets/brand/logo.png" alt="Logo Caramelo PKG fornecida pelo usuário" width="140">

## Consulte a memória do projeto

| Preciso consultar | Documento |
| --- | --- |
| O que funciona e o que falta | [Estado atual](docs/ESTADO_ATUAL.md) |
| Cada versão, inclusive falhas | [Histórico b1–b23](docs/versoes/INDICE.md) |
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

O b23 consulta o HD estendido por um descritor de diretório preservado antes de restaurar o contexto do aplicativo. O usuário confirmou a capacidade exibida. Essa alternativa é somente diagnóstica: não comprova reconexão após remoção e bloqueia escrita antes de criar pastas ou arquivos. A abertura relativa falha com EINVAL tanto no volume externo quanto em um controle interno; a causa exata permanece em investigação. O cartão fixo “HD estendido 2” pode aparecer indisponível mesmo sem segundo disco — classificação a corrigir.

**Próxima etapa:** resolver a abertura relativa, indicar corretamente volumes ausentes e validar escrita na pasta exclusiva antes de liberar downloads externos. Extração, instalação de outros PKGs e segundo plano continuam pendentes. [Registro do b23 e aprovação](docs/versoes/b23.md).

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
