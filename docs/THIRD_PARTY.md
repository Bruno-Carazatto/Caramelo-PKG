# Código e dados de terceiros

O núcleo deste projeto deriva de [jpemendonca/PS5-Download-Manager](https://github.com/jpemendonca/PS5-Download-Manager), revisão `4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9`, sob GPL-3.0. A licença completa está em `LICENSE`.

Foram reaproveitados e adaptados os módulos `dl`, `http`, `fs`, `json`, `log`, `util`, `history`, `settings`, `resolve`, `ui_text` e `web`; os testes C de parsing, arquivos, downloads, resolução e configurações; e o gerador `tools/embed_web.py`. O servidor foi reduzido às funcionalidades disponíveis, e a interface web e o ponto de entrada PS4 foram escritos para esta adaptação. As mudanças incluem backend PS4, limite padrão de oito conexões, verificação TLS por padrão, buffers de caminhos, tratamento de requisições incompletas e isolamento dos dados internos.

`certs/mozilla-roots.pem` é o conjunto de certificados Mozilla fornecido pelo projeto de origem, sob [MPL-2.0](https://www.mozilla.org/MPL/2.0/), conforme a atribuição do original. O projeto de origem identifica o conjunto como proveniente do pacote Ubuntu `ca-certificates` versão `20260601~26.04.1`. Os certificados são incorporados ao executável para o backend HTTPS do console.

OpenOrbis 0.5.4 e LLVM/Clang são ferramentas externas de compilação; suas distribuições completas não foram copiadas para o repositório. O pacote produzido usa a libc e o runtime OpenOrbis e referencia bibliotecas de sistema do PS4. A interface não usa fontes, scripts ou recursos remotos.

A libc musl fornecida pela OpenOrbis tem licença MIT e permissões adicionais para arquivos de inicialização. A atribuição completa está em `licenses/musl-COPYRIGHT` e acompanha o PKG em `sce_sys/third-party.txt`.

O pacote b2 inclui `sce_sys/about/right.sprx` do exemplo `hello_world` da distribuição OpenOrbis 0.5.4. Esse módulo de informações foi criado por IDC no projeto OpenOrbis, sob GPL-3.0. Seus arquivos de origem e Makefile acompanham o código em `third_party/openorbis-right`.

A partir do pacote b3, também são incluídos os módulos abertos `sce_module/libc.prx` e `sce_module/libSceFios2.prx` fornecidos pelo mesmo exemplo OpenOrbis. São os stubs do projeto OpenOrbis, não bibliotecas extraídas de jogos ou do firmware. Seus arquivos de origem e Makefiles acompanham o código em `third_party/openorbis-runtime`, sob a licença GPL-3.0 do projeto OpenOrbis.

O b6 utiliza declarações e o adaptador de syscall da [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), revisão `bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7`, sob MIT, Copyright (c) 2022 GoldHEN. A licença está em `third_party/goldhen-sdk/LICENSE` e é incluída no PKG. Foram preservados `GoldHEN.h` e `Syscall.h`; em `Syscall.c`, a inclusão de `Common.h` foi substituída por `Syscall.h` e as funções auxiliares de carregamento de PRX foram removidas. O aplicativo usa somente consulta de versão da SDK, solicitação de permissões do próprio processo e restauração das credenciais. Não compila funcionalidades de leitura de outros processos, injeção de PRX ou patches.

O ícone inicial foi desenhado localmente. A partir do b18, capa e logo foram fornecidas pelo usuário; os originais estão em `assets/brand` e suas versões mecânicas em `assets/icon0.png` e `assets/brand/logo.png`. Não foi inferida uma licença de terceiros nem relicenciamento pela GPL para essas artes. A tipografia web usa as fontes disponíveis no navegador.

A interface nativa do b19 incorpora um atlas raster gerado a partir de `assets/fonts/DejaVuSans.ttf`. A licença Bitstream Vera e a informação de alterações DejaVu estão em `licenses/DejaVu-fonts.txt` e são incluídas no PKG. O atlas usa o nome interno Caramelo UI; o TTF original DejaVu é preservado. Não há dependência de um serviço remoto de fontes.

As três fotografias de cães em `assets/caramelos` foram indicadas pelo usuário para a apresentação satírica do repositório. Seus links e hashes estão em `assets/caramelos/CREDITOS.md` e `origens.json`. Não foram incorporadas ao executável nem relicenciadas pela GPL do código.
