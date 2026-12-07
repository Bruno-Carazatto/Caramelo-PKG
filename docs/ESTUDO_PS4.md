# Adaptação do PS5 Download Manager para PS4

O objetivo é entregar um aplicativo instalável `.pkg` para PS4 12.52 com GoldHEN que baixe arquivos diretamente para o armazenamento escolhido. O núcleo do PS5 Download Manager oferece uma base reaproveitável; inicialização, permissões, rede, instalação de pacotes e apresentação no console precisam de adaptação e testes de plataforma.

## Referência estudada

Repositório: [jpemendonca/PS5-Download-Manager](https://github.com/jpemendonca/PS5-Download-Manager). Árvore consultada em 5 de dezembro de 2026, commit `4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9`. As referências de arquivos abaixo apontam para essa revisão.

O aplicativo original é escrito em C e gera um payload ELF para PS5. A interface fica em um HTML incorporado ao executável. O servidor HTTP usa a porta 8130 e expõe rotas para downloads, arquivos, extração e instalação. Há caminhos condicionais para testes no computador, separados das chamadas ao console.

Fontes: [Makefile](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/Makefile), [build PS5](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/ps5.mk), [servidor](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/src/web.c).

## O que reaproveitar e adaptar

| Área | Base do original | Trabalho para PS4 |
| --- | --- | --- |
| Downloads | `dl.c`, `http.h`: segmentos, fila, pausa e retomada | Preservar a lógica; adaptar transporte, persistência e limites |
| HTTP e HTTPS | `http.c`: backend com bibliotecas do PS5 | Conferir cabeçalhos, assinaturas, inicialização e TLS no SDK do PS4 |
| Arquivos | `fs.c`, `fs.h`: navegação e operações | Validar mounts, permissões e proteção de caminhos no PS4 |
| Extração | `arc*.c`, `extract.c` e bibliotecas externas | Compilar dependências para PS4 e medir memória e espaço temporário |
| Metadados de PKG | Parte de `pkg.c` reconhece pacotes PS4 | Separar leitura de metadados do instalador de plataforma |
| Instalação | `pkg.c` chama APIs e usa privilégios do PS5 | Implementar backend PS4 e consultar o resultado real do sistema |
| Interface web | `web/index.html`, com português e inglês | Validar JavaScript, controle e teclado no navegador do PS4 |
| Inicialização e ícone | `main.c`, `launcher.c` e build de payload | Criar ciclo de vida de aplicativo PS4 e empacotamento `.pkg` |

Isso é uma avaliação de portabilidade, não uma garantia de compilação sem alterações. Mesmo APIs com nomes semelhantes podem ter estruturas, símbolos ou requisitos diferentes.

Fontes adicionais: [downloads](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/src/dl.c), [HTTP](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/src/http.c), [PKG](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/src/pkg.c).

## Aplicativo instalado e pacotes baixados

Existem dois fluxos distintos:

1. Gerar e instalar o `.pkg` do próprio PS4 Download Manager.
2. Usar o aplicativo para instalar outros pacotes PS4 que o usuário selecionou.

A proposta é usar OpenOrbis para compilar o aplicativo e gerar o pacote. O exemplo oficial mostra compilação e linkedição, geração de `eboot.bin`, criação de `sce_sys/param.sfo`, projeto GP4 e empacotamento com `PkgTool.Core`. Renomear o ELF original para `.pkg` não gera um aplicativo instalável.

Para instalar pacotes selecionados, investigar as APIs PS4 de AppInstUtil e BGFT. O Remote Package Installer de flatz demonstra registro e acompanhamento de tarefas BGFT a partir de URLs, mas seu código histórico e requisitos não comprovam compatibilidade com firmware 12.52. A instalação de um arquivo local precisará de uma prova própria; uma eventual entrega via HTTP local também dependerá de teste do ciclo de vida do servidor.

Fontes: [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), [Makefile de exemplo](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/hello_world/Makefile), [instalador de referência](https://github.com/flatz/ps4_remote_pkg_installer/blob/master/installer.c).

## Página no console e execução em segundo plano

Este é o primeiro risco de arquitetura. O README do Remote Package Installer relata que um aplicativo PS4 perde a capacidade de atender comandos pela rede quando é suspenso. Tarefas entregues ao serviço de instalação do sistema têm um ciclo de vida diferente dos downloads executados pelas threads do aplicativo.

Portanto, abrir o navegador do PS4 enquanto o gerenciador roda pode interromper o servidor e os downloads. Esse comportamento precisa ser medido no PS4 12.52 com o GoldHEN do usuário antes de prometer a experiência solicitada.

O teste inicial deve verificar se o servidor continua respondendo ao abrir o navegador, voltar à tela inicial e alternar aplicativos. Se houver suspensão, avaliar uma interface web dentro do aplicativo ou um serviço compatível com o ambiente. Acesso por celular ou PC, mantendo o aplicativo aberto no console, permite testar o núcleo enquanto a solução de uso no próprio PS4 é definida. Isso não substitui o requisito final de página no console.

Fonte: [README do Remote Package Installer](https://github.com/flatz/ps4_remote_pkg_installer/blob/master/README).

## Arquitetura proposta

Separar a lógica compartilhada dos backends de computador e PS4:

- Núcleo: fila, planejamento de segmentos, retomada, histórico, operações de arquivos e extração.
- Plataforma: inicialização, notificações, transporte HTTP/TLS, armazenamento e instalação de PKGs.
- Interface: HTML servido localmente, sem depender de um servidor externo para transferir os arquivos.
- Build: testes no computador e alvo independente de empacotamento PS4.

A pasta proposta de dados é `/data/ps4dm`, com subpasta de downloads, configurações, fila e logs. A existência, acesso e persistência desse caminho devem ser verificados no console. Unidades USB só devem aparecer após detecção de montagem e verificação de acesso. Não assumir que as raízes de armazenamento do PS5 existem no PS4.

## Comportamento esperado

- Aceitar primeiro links diretos HTTP e HTTPS; informar quando a resposta é uma página HTML.
- Usar conexões simultâneas apenas quando o servidor respeitar os intervalos solicitados. Começar a medição com 1, 4, 8 e 16 conexões; escolher o padrão com dados do PS4.
- Gravar arquivos temporários e estado da retomada; finalizar o nome apenas após concluir o download.
- Conferir tamanho e validadores do servidor para evitar combinar versões diferentes de um arquivo.
- Retomar a fila após reabrir o aplicativo; separar pausa de cancelamento.
- Permitir escolher pasta, criar pasta, copiar, mover, renomear e excluir, com confirmação para exclusão.
- Restringir operações às raízes permitidas e impedir saída por caminhos relativos ou links simbólicos.
- Conferir espaço e nomes de entradas antes da extração; manter os arquivos originais até uma exclusão explícita.
- Mostrar instalação como concluída somente após confirmação do sistema; preservar o PKG baixado.
- Validar certificados HTTPS. A implementação original permite ignorá-los; esse comportamento não deve virar padrão por simples cópia.

Links de hospedadores, arquivos multipartes e formatos de extração adicionais entram após o caminho básico. A captura de links por leitura da memória do navegador do PS5 depende daquela plataforma e não faz parte da primeira adaptação.

## Etapas e critérios de conclusão

1. **Viabilidade de plataforma:** compilar um aplicativo mínimo em `.pkg`, instalá-lo no PS4 e testar servidor HTTP, gravação em disco, HTTPS e suspensão ao abrir o navegador.
2. **Download real:** baixar arquivo conhecido e conferir seus bytes; testar servidor com e sem suporte a Range, queda de conexão, pausa e retomada após reiniciar o aplicativo.
3. **Gerenciamento de arquivos:** validar operações no armazenamento interno e USB, espaço insuficiente e proteção de caminhos.
4. **Extração:** começar com ZIP, validar conteúdo e erros; expandir formatos com as dependências compiladas para PS4.
5. **Instalação:** instalar um PKG de teste autorizado, acompanhar a tarefa e tratar falha, falta de espaço e interrupção.
6. **Experiência final:** validar a página no console e no celular, navegação por controle, português, desempenho e um PKG reproduzível.

Cada etapa deve distinguir resultados obtidos no computador de resultados medidos no PS4. O teste da página no próprio console é obrigatório para declarar o objetivo completo.

## Licença e ambiente atual

O original usa GPL-3.0. Uma distribuição derivada que reutilize seu código deve preservar avisos, atribuições e cumprir as obrigações da GPL, incluindo fornecimento do código correspondente. As bibliotecas de terceiros mantêm suas respectivas licenças.

Fontes: [licença do original](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/LICENSE), [dependências](https://github.com/jpemendonca/PS5-Download-Manager/blob/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/deps.mk).

A pasta de trabalho estava sem código do aplicativo no início do estudo. Na inspeção inicial, `make` e Python estavam disponíveis; `clang` e `ld.lld` não foram encontrados no PATH, e `OO_PS4_TOOLCHAIN` não estava definida. Será necessário preparar a toolchain antes de gerar o primeiro pacote. Não houve compilação, instalação ou teste no console nesta etapa.
