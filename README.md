# Caramelo PKG

Repositório oficial do projeto Caramelo PKG: código, aprendizados, falhas, acertos, fontes, testes e evolução de um gerenciador de downloads para PS4 desbloqueado.

A versão atual é o **Caramelo PKG 0.1.28 b29**, com o HD estendido como destino da fila normal, sem o teto experimental de64MiB. No PS4,96MiB/quatro conexões/hash, pausa/retomada na mesma abertura e HTTPS interno/externo com hashes passaram. Publicação aprovada em11/12/2026. Há oito novas reservas por HD por abertura e nomes físicos gerados; a retomada após salvar/encerrar e reabrir com o HD conectado também passou no PS4, com publicação das evidências aprovada. Ambiente: PS4 12.52/Hen Loader LP v1.0 baseado em GoldHEN2.4b18.7. Polimento da imagem pixelada continua adiado.

<img src="assets/brand/logo.png" alt="Logo Caramelo PKG fornecida pelo usuário" width="140">

## Consulte a memória do projeto

| Preciso consultar | Documento |
| --- | --- |
| O que funciona e o que falta | [Estado atual](docs/ESTADO_ATUAL.md) |
| Cada versão, inclusive falhas | [Histórico b1–b29](docs/versoes/INDICE.md) |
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

O b29 preserva descritores de arquivos privados do HD preparados antes de restaurar o contexto do aplicativo. O motor normal recebe esses descritores, com múltiplas conexões, controle de espaço e checkpoints. Não há troca de contexto durante downloads, montagem de volumes ou liberação dos diretórios de jogos/sistema. Os nomes solicitados são exibidos na fila; o nome físico gerado é informado separadamente. Concluídos não são reciclados. Reservas vazias/parciais podem permanecer; limpeza/renomeação externa ainda pendentes.

A retomada externa entre aberturas foi confirmada no mesmo b29:9109504 bytes recuperados,96MiB final/hash correto e preservação de concluídos. [Procedimento e limites](docs/TESTE_REABERTURA_B29.md). Não comprova interrupção de energia nem remoção a quente.

**Próxima etapa planejada:** validar arquivos acima de4GiB e sua limpeza segura. Extração, instalação de PKGs e segundo plano continuam pendentes. [Resultado e limites b29](docs/versoes/b29.md).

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
