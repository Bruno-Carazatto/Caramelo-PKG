# Teste do gerenciador b17 no PS4

Alvo: PS4 12.52, Hen Loader LP v1.0 / GoldHEN 2.4b18.7. O pacote é de desenvolvimento. O perfil 1 do b17 já passou no console em escrita, espaço, HTTPS, integridade SHA-256, recusa de certificado inválido e operações de arquivos. Os testes no computador validam compilação, API e lógica; o contexto GoldHEN e o TLS nativo precisam do console.

## Instalação e acesso

1. Feche o gerenciador pelo botão de encerramento da página ou pelo menu normal do console.
2. Instale `dist/PS4-Download-Manager-0.1.16-b17-test.pkg` pelo Package Installer, com GoldHEN ativo.
3. Abra **PS4 Download Manager Test b17** e mantenha-o em primeiro plano.
4. Acesse `http://IP_DO_PS4:8130` pelo computador ou celular da mesma rede. O IP usado nos testes foi `192.0.2.10`.

O aplicativo ainda não desenha uma interface na TV. A página está disponível pela rede, e a ausência de interface nativa no console é uma limitação conhecida. O PKG instala o gerenciador; a instalação de outros PKGs pelo gerenciador ainda não está implementada.

## Verificações antes do download

- `/api/state` deve indicar versão 0.1.16 e build 17.
- `/api/fs/list?path=/data/ps4dm/downloads` deve responder com sucesso.
- `/api/fs/roots` deve fornecer capacidade e espaço livre atuais, com `space_error: null`, para considerar o problema de espaço resolvido nesse contexto.
- No log, confira os testes de um byte: `fstat_size=1`, `stat_size=1`, I/O, fechamento e limpeza sem erros.

A seleção automática testa até oito configurações construídas a partir de dois backups oficiais. Todas preservam os IDs POSIX e as três referências de diretório originais. Os bits do índice selecionam somente campos do contexto concedido: bit 0, capacidades; bit 1, autoridade; bit 2, prison. Não há valores de kernel inventados ou calculados por offsets.

Cada configuração deve passar em escrita nas duas pastas e threads, consulta de espaço e enumeração de CAs. Procure `storage: profile N write=1 free=... CA_count=...` e a mensagem de seleção. Se nenhuma passar, o programa restaura o backup original. Nesse caso, a escrita e o HTTPS podem funcionar, mas o espaço pode continuar indisponível; isso não deve ser contado como correção simultânea dos requisitos.

No teste físico do b17, o perfil zero preservou escrita e CAs, mas a consulta de espaço foi recusada. O perfil 1 passou nos três requisitos: capacidades concedidas, com prison, autoridade, diretórios e IDs originais.

O b16 confirmou recusa do syscall chroot com EPERM. O b17 usa a API de backup/restauração GoldHEN para aplicar os campos capturados, sem chroot ou trocas POSIX por syscalls separados. A referência ao diretório original é mantida até a restauração completa.

## Teste HTTPS e integridade

O ID 5 que falhava nos builds anteriores concluiu no fallback do b16, com hash correto. Para testar o b17, crie um novo download com nome `ps4dm-teste-b17-https-LICENSE.txt`, mantendo a verificação de certificados ativada (`insecure=false`). Fonte fixa:

`https://raw.githubusercontent.com/jpemendonca/PS5-Download-Manager/4a0e0d3d561e73e96cd0e37d6515cdf06c4726b9/LICENSE`

Essa transferência passou no b17 e seu hash foi conferido via FTP. O tamanho esperado é 32458 bytes e o SHA-256 de origem é `3984580d3f23156e3e30e1df6ad47e40a48351d5c727bda7a6c5bbc55dccabf5`. Verifique estado done, ausência de erro TLS, tamanho da listagem e hash por leitura independente. Nos testes anteriores, o usuário disponibilizou o FTP GoldHEN na porta 2121. Esse FTP serve apenas à conferência e não é uma dependência do downloader.

Um teste separado em `https://self-signed.badssl.com/` confirmou recusa com cert_error=true, insecure=false e zero bytes; a entrada intencionalmente falha foi removida da fila e do histórico. Um HTTPS válido posterior também passou, recebendo outro nome porque o nome solicitado já existia.

Depois, confira novamente a consulta de espaço e as operações de arquivos em cópias temporárias. Preserve os arquivos de origem e remova somente os arquivos criados para o teste.

## Resultados já confirmados e limites

HTTP com quatro conexões, pausa/retomada, retomada de 4 MiB após fechar/reabrir até completar 16 MiB, e SHA-256 correspondente passaram no console. Metadados, criação de pasta, cópia de 16 MiB, renomeação, movimentação e exclusão de cópia temporária também passaram. O histórico foi preservado entre versões.

Os dados ficam em `/data/ps4dm/downloads`; estado em `/data/ps4dm/state`, e log em `/data/ps4dm/ps4dm.txt`. A API de arquivos acessa apenas a pasta de downloads. A página não usa senha; utilize a rede local de teste.

USB, extração, instalação de outros PKGs e interface dentro do aplicativo no console ainda precisam ser implementados. Execução em segundo plano, uso do navegador do próprio console e prevenção de repouso continuam pendentes de validação ou implementação.
