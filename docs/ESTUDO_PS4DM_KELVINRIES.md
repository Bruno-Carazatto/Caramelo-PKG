# Referência adicional: PS4 Download Manager de Kelvin Ries

Consulta em18/12/2026: [repositório](https://github.com/kelvinries/PS4-Download-Manager), commit [b99ba91fc7951a6e72f90dfb4722850c49ae5ed2](https://github.com/kelvinries/PS4-Download-Manager/tree/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2), revisão datada17/12/2026. README indica0.16.53. Estudados12 arquivos de código/documentação; não executados scripts, não instalado PKG, nenhum código importado para Caramelo. [Licença GPL3](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/LICENSE); origem no PS5 Download Manager de jpemendonca atribuída pelo autor. Manter atribuições se houver reutilização futura; esta consulta não troca a identidade/escopo do Caramelo.

## O que ajuda e seus limites

| Área | Observação da referência | Uso possível no Caramelo |
| --- | --- | --- |
| Trabalho em segundo plano | README descreve app web/TV e daemon iniciado pelo PayLoader do GoldHEN | Estudar ciclo de vida, comunicação e recuperação antes de desenhar serviço próprio; não ativar daemon/porta automaticamente |
| Instalação | src/pkg.c relata recusa0x80990050 no app do autor e delegação ao daemon/BGFT | Comparar tratamento de erros; nosso fluxo no12.52 já passou com homebrews próprios, então não substituir o backend validado por hipótese de outro ambiente |
| Download e persistência | src/dl.c contém gravação temporária/rename, fsync e tratamento de nomes/conclusão | Referência para futuros testes de falha/rede/espaço e recuperação, preservando os testes físicos do Caramelo |
| Acesso à página | src/web.c combina validação de origem e código/credencial exibido na TV | Avaliar pareamento como melhoria futura, sem copiar exceções de extensões nem presumir compatibilidade |
| Tela/controle | src/tvpad.c trata entrada/rolagem e estado sincronizado | Consultar organização de eventos; manter nossa navegação nativa e cores já aprovadas |
| Armazenamento | Há abstração de arquivos e encaminhamento de operações ao daemon | Distinguir USB comum do HD estendido do nosso ensaio; caminhos/permissões não são equivalentes automaticamente |

O autor relata testes em13.04 e14.02 no [README](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/README.md). Esses relatos não comprovam execução no nosso12.52/Hen Loader LP baseado em GoldHEN2.4b18.7. Velocidades e compatibilidades publicadas por terceiros não foram medidas aqui. Daemon, instalação automática, atualização automática, provedores e serviços externos não foram incorporados nem passam a ser requisitos por constarem da referência.

Links diretos estudados: [pkg.c](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/src/pkg.c), [dl.c](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/src/dl.c), [web.c](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/src/web.c), [tvpad.c](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/src/tvpad.c), [comparação do autor com PS5DM](https://github.com/kelvinries/PS4-Download-Manager/blob/b99ba91fc7951a6e72f90dfb4722850c49ae5ed2/docs/COMPARATIVO-PS5.md). A comparação é do autor, não validação feita em nossos consoles.

## Decisão de produto do usuário

Em18/12/2026 o usuário retirou extração de compactados do escopo. Não implementar ZIP/RAR/7z, senha de arquivo ou instalação automática após extração. O sinalizador histórico extract=false continua desabilitado por compatibilidade e não representa pendência de implementação. Menções em versões/relatos anteriores ficam preservadas como história. O objetivo é o gerenciador Caramelo com downloads/PKGs/controle próprios, não reproduzir todas as funções desta referência.
