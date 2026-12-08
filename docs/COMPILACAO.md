# Compilação e execução

## Executar e testar no computador

Requisitos: compilador C, `make`, Python 3 e Node.js para verificar o JavaScript. O backend de desenvolvimento aceita downloads HTTP; o HTTPS usa as bibliotecas do console no build PS4.

```bash
make host
PS4DM_HOME=/tmp/ps4dm-dev ./build/host/ps4dm
```

Abra `http://127.0.0.1:8130`. Os downloads ficam em `/tmp/ps4dm-dev/downloads`.

```bash
make test
```

Os testes usam servidores HTTP locais e diretórios temporários. Não execute um segundo gerenciador na porta 8130 durante a integração.

## Compilar o PKG

Requisitos: OpenOrbis PS4 Toolchain 0.5.4, Clang 18, LLD 18 e Python 3. Defina `OO_PS4_TOOLCHAIN` para a raiz da distribuição extraída, onde existem `lib/crt1.o` e `bin/linux/create-fself`.

```bash
export OO_PS4_TOOLCHAIN=/caminho/para/OpenOrbis/PS4Toolchain
export CC_PS4=clang-18
export LD_PS4=ld.lld-18
make ps4
```

O script gera `eboot.bin`, `param.sfo`, o projeto GP4 e o PKG, e executa `pkg_validate`. O `PkgTool.Core` desta distribuição depende de OpenSSL 1.1 no computador. Em sistemas atuais, essa biblioteca pode ser extraída em uma pasta separada e exposta ao processo por `LD_LIBRARY_PATH`. Os ajustes de extração do runtime .NET e de globalização já estão no script de build. Essa dependência do empacotador não é incluída no aplicativo PS4.

O build usa o título `PSDM00004` e o Content ID `IV0000-PSDM00004_00-PS4DOWNLOADMGR00`. O `APP_VER` do SFO no b23 é `0.32`, enquanto a versão do projeto é `0.1.22` (no b19 eram `0.28` e `0.1.18`). A inclusão de `sce_sys/about/right.sprx` segue o exemplo oficial OpenOrbis; esse módulo atende à tela de informações e não é, por si só, uma causa comprovada do erro ao abrir.

Para gerar o diagnóstico, execute `python3 tools/build_ps4.py --diagnostic` com o mesmo ambiente de compilação. O diagnóstico b3 mantém o executável do b2 byte a byte para isolar a correção do pacote. Ele usa outro título, `PSDM00005`, não acessa arquivos nem rede e deve mostrar uma notificação de abertura. Antes do empacotamento, `tools/validate_ps4.py` verifica os arquivos do manifesto, os segmentos de memória, o ponto de entrada e a correspondência entre SELF e OELF. A validação no computador não substitui o teste de execução no PS4.

## Origem e licença

Derivado do PS5 Download Manager, sob GPL-3.0. Consulte [LICENSE](../LICENSE) e [atribuições](THIRD_PARTY.md). A distribuição de teste acompanha um ZIP do código correspondente.

O estudo, as dependências de plataforma e os critérios de validação estão em [docs/ESTUDO_PS4.md](ESTUDO_PS4.md).

## Arte da interface nativa

Os builds normais usam `assets/native-ui.bin` já gerado e o incorporam ao executável; não dependem de Pillow. Para regenerar o atlas de fontes e a logo rasterizada, use Python com Pillow e execute `python3 tools/prepare_native_assets.py`. O arquivo TTF DejaVu Sans e a licença correspondente estão no repositório. A regeneração mecânica do ícone/logo fornecidos pelo usuário é feita por `tools/prepare_brand_assets.py`.

Os testes de catálogo, renderização nativa e adaptador de vídeo com APIs simuladas fazem parte de `make test`. Eles produzem imagens PPM em `build/screenshots`, verificam limites de buffers e falhas de inicialização. Somente o PS4 permite validar a saída física de vídeo e o controle real.
