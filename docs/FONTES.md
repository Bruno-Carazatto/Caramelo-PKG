# Fontes e consultas

Referências usadas na investigação e preservadas nos documentos originais. A consolidação deste índice ocorreu em 7 de dezembro de 2026; isso não atribui essa data a todas as consultas históricas. Priorize os commits fixos quando houver correspondência de versão.

| Área | Referência | Uso no projeto |
| --- | --- | --- |
| Base original | [PS5 Download Manager](https://github.com/jpemendonca/PS5-Download-Manager/tree/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9) | Núcleo C, testes e licença GPL |
| Toolchain | [OpenOrbis 0.5.4](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4) | Build, módulos abertos e exemplo de pacote |
| libc | [OpenOrbis musl](https://github.com/OpenOrbis/musl) | Limites de realpath, statvfs, lstat e fstat |
| SDK GoldHEN | [Revisão estudada](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/tree/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7) | Backup, concessão e restauração do contexto do processo |
| SDK GoldHEN | [Issue 7](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/issues/7) | Referência sobre retorno de versão por errno; não autoriza normalizar erros de mutação |
| Instalação remota | [flatz Remote PKG Installer](https://github.com/flatz/ps4_remote_pkg_installer) | Estudo de instalação; não integra o gerenciador atual |
| Navegação de arquivos | [Lapy PS4 Xplorer](https://github.com/Lapy055/PS4-Xplorer) | Referência de navegação por controle e operações; não comprovada correspondência com o binário 2.10 |
| ABI | [FreeBSD 9 struct stat](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/sys/stat.h) | Layout de metadados |
| Credenciais | [FreeBSD kern_prot.c](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/kern/kern_prot.c) | Estudo de IDs POSIX; comportamento do PS4 validado separadamente |
| Volumes | [FreeBSD vfs_syscalls.c](https://github.com/freebsd/freebsd-src/blob/releng/9.0/sys/kern/vfs_syscalls.c) | Estudo de consultas e contexto de montagem |
| TLS | [BadSSL](https://github.com/chromium/badssl.com/blob/master/README.md) | Teste negativo com certificado autoassinado |
| Arte satírica | [Créditos das imagens](../assets/caramelos/CREDITOS.md) | Os três links fornecidos pelo usuário |

Os demais links de código, estudos de PKG e evidências permanecem em [Estudo PS4](ESTUDO_PS4.md), [atribuições](THIRD_PARTY.md) e [Validação](VALIDACAO.md). Consultas futuras devem usar o [modelo de investigação](modelos/INVESTIGACAO.md).

## Interface nativa b19

- [Exemplo público de vídeo OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/_common/graphics.cpp): sequência de alocação, buffers e VideoOut. Compilação conferida contra os headers da distribuição 0.5.4.
- [Exemplo de controle OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/input/input/controller.cpp): Pad e usuário inicial.
- [NULL_store](https://github.com/lastrowcritic/null-store-ps4): estudo de arquitetura nativa; sem incorporar seus binários ou catálogos.
- [FPKGi](https://github.com/ItsJokerZz/FPKGi), [Infinitykkj](https://github.com/infinitykkj/Infinitykkj-STORE-PS4) e [Remote PKG Installer](https://github.com/flatz/ps4_remote_pkg_installer): [estudo e limites de correspondência](ESTUDO_INTERFACES_PKGS.md).


## Armazenamento externo b20–b23

- [PSDevWiki Partitions](https://www.psdevwiki.com/ps4/Partitions) e [Devices](https://www.psdevwiki.com/ps4/Devices): distinção entre dispositivo, volume e montagem; não determinam acesso do processo. Caminho /mnt/ext0 confirmado separadamente no console.
- [PSDevWiki Syscalls](https://www.psdevwiki.com/ps4/Syscalls): diferenças em relação a FreeBSD; não usar nomes declarados como prova de implementação em todo firmware.
- [Itemzflow utils.cpp](https://github.com/LightningMods/Itemzflow/blob/main/itemzflow/source/utils.cpp): caminhos /mnt/ext0 e /mnt/ext1 para pacotes; referência de arquitetura, sem transplantar contexto de credenciais ou presumir compatibilidade de libc.
- [musl openat](https://github.com/OpenOrbis/musl/blob/master/src/fcntl/openat.c), [mkdirat](https://github.com/OpenOrbis/musl/blob/master/src/stat/mkdirat.c) e [unlinkat](https://github.com/OpenOrbis/musl/blob/master/src/unistd/unlinkat.c): wrappers e stubs PS4; a troca para chamada nativa não resolveu o EINVAL observado.
- O usuário forneceu uma lista ampla de links homebrew; priorizados OpenOrbis, Itemzflow e documentação de filesystem. Não houve auditoria completa de todos os projetos, nem incorporação de seus binários.

## Inventário inicial b51 — 16/12/2026

[Estudo e referências com commit](ESTUDO_APLICATIVOS_INSTALADOS.md). PS4 Plugins Manager MIT e Itemzflow GPL3 consultados; nenhum código executado/importado. Listagens reais somente por FTP, com dados privados fora da publicação.

## Referência adicional solicitada em18/12/2026

[PS4 Download Manager — kelvinries](https://github.com/kelvinries/PS4-Download-Manager), GPL3, commitb99ba91fc7951a6e72f90dfb4722850c49ae5ed2. [Estudo, diferenças, utilidade e limites](ESTUDO_PS4DM_KELVINRIES.md). Código não executado/importado. Extração fora do escopo do Caramelo.
