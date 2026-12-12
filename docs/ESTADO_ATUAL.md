# Estado atual e próximos passos

**Teste posterior à publicação b29:** a retomada no HD após salvar/encerrar e reabrir passou no PS4:9109504 bytes recuperados,96MiB final/hash correto, quatro conexões. [Evidência](TESTE_REABERTURA_B29.md) aprovada para publicação em11/12/2026. Nenhum código foi alterado.

Versão atual: **0.1.28/b29**, firmware12.52, Hen Loader LP v1.0 / GoldHEN2.4b18.7. Usuário aprovou publicação em11/12/2026 após HTTP externo96MiB/hash, quatro conexões, pausa/retomada na mesma abertura e HTTPS interno/externo/hash. O HD é destino da fila normal sem teto64MiB, com oito novas reservas por abertura e nomes físicos gerados. Recuperação externa após salvar/encerrar e reabrir passou no PS4. Operação manual detalhada das demais funções continua pendente. [Evidências e limites](versoes/b29.md).

| Área | Estado e alcance da evidência |
| --- | --- |
| Instalar e abrir o gerenciador em PKG | Instalação/abertura acompanhadas até b29; API confirmou0.1.28/build29 |
| Interface e navegação no próprio PS4 | Confirmadas pelo usuário no b19; API informou vídeo/controle sem erro |
| Qualidade visual da interface nativa | Imagem pixelada relatada pelo usuário; polimento adiado |
| HTTP com conexões simultâneas | B29:96MiB no HD pela fila normal, quatro conexões aceitas e SHA256 correto |
| HTTPS e SHA-256 | B29: HTTPS interno e externo35149 bytes, certificado estrito e hashes confirmados |
| Espaço e escrita simultâneos | Validados no b17; API do b18 confirmou consulta de espaço; testes locais do b19 passaram |
| Pausa, retomada e recuperação após reabrir | Interno validado antes do b19; b29 externo: pausa/retomada na mesma abertura passou. Reabertura externa passou no PS4 com checkpoint exato e hash final |
| Operações de arquivos pela rede | Validadas antes do b19; regressões locais passaram; interface nativa de arquivos é somente leitura/navegação |
| Catálogo persistente no console e envio pela web | Implementados no b19 e testados localmente; teste físico detalhado pendente |
| Teclado próprio e confirmação de download na TV | Implementados; testes locais passaram; usuário confirmou navegação geral, não cada operação |
| HD em armazenamento estendido do PS4 | B29: fila normal96MiB/hash, pausa/retomada em uso e HTTPS/hash passaram. Oito novas reservas por abertura, nomes físicos gerados; reabertura normal também passou |
| Abertura relativa de diretórios | b24–b25 confirmaram falha relativa com flags zero/open ponto; absoluto funciona. Bootstrap passou a usar caminhos absolutos |
| Segundo cartão de HD estendido | Posição fixa, agora indicada como não detectada ao abrir quando a captura inicial não a encontrou |
| Pendrive/HD comum em exFAT ou FAT32 | Ainda pendente |
| Extração e instalação de outros PKGs | Ainda pendentes |
| Segundo plano, repouso, arquivos muito grandes e uso prolongado | Ampliar implementação/validação antes de prometer suporte |

A tela preta do b18 decorria da ausência de renderizador. O b19 usa VideoOut, Pad e UserService com desenho próprio em C; a navegação física foi confirmada pelo usuário. Quadros submetidos na API são diagnósticos e, isoladamente, não comprovam a imagem no HDMI. O relato do usuário é a evidência da tela funcionando.

A imagem pixelada é uma limitação conhecida, não uma regressão de navegação confirmada. Ainda não há diagnóstico físico que isole sua causa: o código usa framebuffer 1920 × 1080 e atlas raster de fontes, com escalonamento. Melhorias de tipografia, filtragem e navegação foram deixadas para depois por solicitação do usuário.


## Próxima etapa planejada

Validar arquivo acima de4GiB no HD, incluindo tamanho64bits, limites de offsets HTTP, escrita, leitura integral/hash e limpeza do arquivo de teste. Etapa escolhida pelo usuário após aprovar a reabertura. Ainda não testada/aprovada para publicação. A exclusão de concluídos no HD permanece uma limitação do b29; não confundir remover uma linha da fila com apagar o arquivo físico. Definir limpeza segura antes de transferir arquivos grandes. Não alterar permissões/TLS nem diretórios de jogos/sistema.
