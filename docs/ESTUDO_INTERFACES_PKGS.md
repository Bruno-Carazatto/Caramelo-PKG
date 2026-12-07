# Estudo das referências enviadas — 7/12/2026

Estado: estudo consolidado na atualização b19 aprovada; nenhum PKG ou conteúdo das lojas foi publicado, executado ou incorporado. Os metadados foram lidos dos seis arquivos fornecidos; os projetos públicos foram consultados separadamente. Não foi comprovado que cada binário corresponde byte a byte ao código atualmente publicado.

| Arquivo fornecido | Identidade lida no SFO | O que foi comprovado |
| --- | --- | --- |
| 2-FPKGi.pkg | FPKGi / PKGI13337 / APP_VER 01.00 / VERSION 01.10 | Metadados e SHA-256 locais; o projeto público de ItsJokerZz contém um projeto Unity, com ProjectVersion 2017.2.0p2. A identidade/versão não prova correspondência exata com o binário enviado. |
| 4-DiPlay.pkg | Diplay Games / DPLY00121 / APP_VER 01.00 / VERSION 01.00 | Metadados e SHA-256 locais; repositório oficial do aplicativo PS4 não identificado. O projeto GitHub shihabal3amri/DiPlay encontrado na busca é para CarPlay/Android e não é esta aplicação. Não usá-lo como documentação do PS4. |
| 6-Infinitykkj-STORE-0.0.12-PS4-Beta-PKG.pkg | Infinitykkj STORE [Beta] / INFI25120 / APP_VER 0.12 | Metadados e SHA-256; encontrado repositório público de distribuição do autor. Seu README curto não documenta o motor de interface. Não inferir framework a partir do tamanho do PKG. |
| NULL_store-PS4-1.0.pkg | NULL_store / NULL00001 / APP_VER 1.00 | Metadados e SHA-256; projeto público atual lastrowcritic/null-store-ps4 usa OpenOrbis, Piglet/OpenGL ES, VideoOut, Pad e UserService. O Makefile e os arquivos atuais documentam um renderizador nativo; não comprova os mesmos detalhes no binário 1.00 enviado. |
| PS4_FLTZ00003_v1.02.pkg | Remote PKG installer / FLTZ00003 / APP_VER 01.00 / VERSION 01.00 | Metadados e SHA-256; fonte pública encontrada em flatz/ps4_remote_pkg_installer, com servidor HTTP e APIs de instalação. O nome v1.02 do arquivo não equivale ao APP_VER do SFO. Não é uma referência suficiente de catálogo visual: o build publicado não lista um renderizador VideoOut. |
| Sandro_Store_Games_Final-1.10.pkg | Sandro Store Games™ Premium 1.10 / SAND00001 / APP_VER 01.00 / VERSION 01.10 | Metadados e SHA-256; não identificado código-fonte oficial verificável do app. Não afirmar que é Unity, web ou outro motor sem evidência adicional. |

Os hashes e os demais campos estão em `resultados/b19-estudo-metadados.json`, com as listas de entradas e os SFOs locais. A leitura dos metadados não é um teste de funcionamento dos aplicativos.

## Aprendizado aplicado ao Caramelo

Um servidor HTTP e uma página HTML não criam automaticamente uma superfície de vídeo no aplicativo. O b18 não inicializa VideoOut/Pad nem executa um renderizador; o usuário confirmou acesso web e tela preta na TV. A API do console foi consultada e confirmou plataforma ps4, versão 0.1.17/build18.

Para o primeiro teste nativo, o Caramelo usa um renderizador próprio em C sobre buffers CPU e a sequência pública VideoOut/Pad/UserService do OpenOrbis. Isso evita depender de Unity ou de um navegador interno suspenso. Não foram copiados código, shaders, catálogos, capas, chaves, módulos ou executáveis dessas lojas. Os perfis de permissões/autoridade de outros projetos não foram transferidos para o Caramelo, preservando a configuração que já passou em HTTPS/espaço/escrita.

O catálogo compartilhado do b19 é próprio e aceita apenas os links adicionados pelo usuário. A página web conserva seu catálogo local; o botão “Enviar lista ao PS4” acrescenta os links ao catálogo persistido no console. O teclado desenhado no aplicativo permite adicionar URLs com o controle. Nenhum conteúdo de teste é distribuído com o catálogo.

## Fontes consultadas

- https://github.com/ItsJokerZz/FPKGi
- https://raw.githubusercontent.com/ItsJokerZz/FPKGi/release/source/ProjectSettings/ProjectVersion.txt
- https://github.com/lastrowcritic/null-store-ps4
- https://raw.githubusercontent.com/lastrowcritic/null-store-ps4/main/Makefile
- https://github.com/infinitykkj/Infinitykkj-STORE-PS4
- https://github.com/flatz/ps4_remote_pkg_installer
- https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/_common/graphics.cpp
- https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/input/input/controller.cpp
- Exemplos e headers da distribuição OpenOrbis 0.5.4 extraída localmente, usada na compilação; nomes/assinaturas conferidos contra esses headers.

## Limites

As fontes online podem evoluir independentemente das versões fornecidas. Uma classificação do código público atual não certifica a compatibilidade desses PKGs com firmware 12.52. Nenhuma loja foi instalada ou executada pelo agente. A navegação física da saída de vídeo/controle do Caramelo foi posteriormente confirmada pelo usuário no b19, com relato de imagem pixelada.

## Inspeção complementar do conteúdo dos arquivos enviados

Foi possível extrair cópias temporárias de FPKGi, DiPlay, Infinitykkj, NULL_store e Remote PKG Installer. Os arquivos originais no pendrive foram apenas lidos. O empacotador tentou abrir DiPlay com acesso de escrita por padrão e foi recusado pelo sistema de arquivos somente de leitura; repetir com uma cópia em /tmp resolveu a falha ambiental, sem alterar o original.

- **FPKGi:** 53 arquivos; `Media/globalgamemanagers`, `UnityEngine.xml`, `UnityOrbisBridge.prx` e `Il2CppUserAssemblies.prx`. Essa evidência agora confirma a presença de Unity no pacote fornecido, sem executar o aplicativo.
- **Infinitykkj:** 86 arquivos; strings/importações no executável incluem VideoOut, Pad, UserService e `SDL_RenderPresent`. Isso sustenta uso de SDL e APIs nativas; não identifica sua versão nem prova o fluxo completo.
- **DiPlay:** 85 arquivos; referências a Pad, UserService, Piglet e `libScePigletv2VSH` no executável. Confirma componentes nativos de controle/renderização, sem atribuir um repositório errado ao aplicativo.
- **NULL_store:** 25 arquivos; referências a VideoOut, Pad e UserService no executável. O código público atual documenta Piglet, mas a correspondência exata da versão extraída não foi certificada.
- **Remote PKG Installer:** quatro arquivos e nenhum dos identificadores gráficos selecionados na varredura. A ausência de strings não prova ausência de qualquer interface; a fonte pública permanece a referência técnica verificável do servidor/instalador.
- **Sandro Store:** a ferramenta falhou em `LibOrbisPkg.PFS.PfsReader.LoadDir`, com “inode 0 is corrupt”. É uma falha deste leitor na extração, não uma conclusão de que o aplicativo esteja corrompido. A classificação do motor continua não comprovada.

Inventários e evidências selecionadas em `resultados/b19-estudo-payload.json`. Strings de um binário são indícios de componentes; não equivalem à análise do fluxo de execução. Não foram copiados binários dessas aplicações para o projeto, para o pacote Caramelo nem para o ZIP de fontes.
