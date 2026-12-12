# Estado atual e próximos passos

**Versão atual aprovada:0.1.31/b32.** Diagnóstico físico de AppInstUtil/BGFT passou, nenhuma tarefa de instalação registrada; publicação explicitamente aprovada em12/12/2026. [Resultados e limites](versoes/b32.md).

 Ciclo5GiB no HD concluído no PS4: quatro conexões, SHA256 integral correto, liberação de conteúdo e remoção do nome após reabrir. Tarefas15 e16 ausentes, nenhuma exclusão pendente, espaço livre igual ao valor antes do teste. [Evidências e limites](versoes/b31.md). Usuário instalou/reabriu e autorizou testes via API; publicação do b31 e histórico b30 aprovada em12/12/2026. Não houve alteração de código durante os testes físicos.

Publicação atual: **0.1.31/b32**, aprovada em12/12/2026. Ambiente PS4 12.52/Hen Loader LP v1.0 baseado em GoldHEN2.4b18.7. B29 já havia validado retomada externa entre aberturas e HTTPS interno/externo. B31 confirmou ciclo5GiB/quatro conexões/hash e limpeza conteúdo/nome, sem troca de contexto durante uso. Oito novas reservas por HD por abertura e nomes físicos gerados continuam. [Evidências e limites](versoes/b31.md).

| Área | Estado e alcance da evidência |
| --- | --- |
| Instalar e abrir o gerenciador em PKG | Instalação/abertura acompanhadas até b31; API confirmou0.1.30/build31 |
| Interface e navegação no próprio PS4 | Confirmadas pelo usuário no b19; API informou vídeo/controle sem erro |
| Qualidade visual da interface nativa | Imagem pixelada relatada pelo usuário; polimento adiado |
| HTTP com conexões simultâneas | B31:5GiB no HD pela fila normal, quatro conexões aceitas e SHA256 integral correto |
| HTTPS e SHA-256 | B29: HTTPS interno e externo35149 bytes, certificado estrito e hashes confirmados |
| Espaço e escrita simultâneos | B31: consulta e escrita passaram; limpeza5GiB retornou o livre ao mesmo valor anterior |
| Pausa, retomada e recuperação após reabrir | Interno validado antes do b19; b29 externo: pausa/retomada na mesma abertura passou. Reabertura externa passou no PS4 com checkpoint exato e hash final |
| Operações de arquivos pela rede | Validadas antes do b19; regressões locais passaram; interface nativa de arquivos é somente leitura/navegação |
| Catálogo persistente no console e envio pela web | Implementados no b19 e testados localmente; teste físico detalhado pendente |
| Teclado próprio e confirmação de download na TV | Implementados; testes locais passaram; usuário confirmou navegação geral, não cada operação |
| HD em armazenamento estendido do PS4 | B31:5GiB/hash e limpeza conteúdo/nome confirmados. B29: retomada entre aberturas e HTTPS/hash. Oito novas reservas por abertura e nomes físicos gerados continuam |
| Abertura relativa de diretórios | b24–b25 confirmaram falha relativa com flags zero/open ponto; absoluto funciona. Bootstrap passou a usar caminhos absolutos |
| Segundo cartão de HD estendido | Posição fixa, agora indicada como não detectada ao abrir quando a captura inicial não a encontrou |
| Pendrive/HD comum em exFAT ou FAT32 | Ainda pendente |
| Extração e instalação de outros PKGs | Ainda pendentes |
| Segundo plano, repouso, arquivos muito grandes e uso prolongado | Ampliar implementação/validação antes de prometer suporte |

A tela preta do b18 decorria da ausência de renderizador. O b19 usa VideoOut, Pad e UserService com desenho próprio em C; a navegação física foi confirmada pelo usuário. Quadros submetidos na API são diagnósticos e, isoladamente, não comprovam a imagem no HDMI. O relato do usuário é a evidência da tela funcionando.

A imagem pixelada é uma limitação conhecida, não uma regressão de navegação confirmada. Ainda não há diagnóstico físico que isole sua causa: o código usa framebuffer 1920 × 1080 e atlas raster de fontes, com escalonamento. Melhorias de tipografia, filtragem e navegação foram deixadas para depois por solicitação do usuário.


## Próxima etapa escolhida em12/12/2026

Implementar instalação de PKGs pelo Caramelo. Antes de registrar uma instalação real, preparar inspeção do pacote (identidade/tamanho/tipo), integração do serviço do PS4 e confirmação explícita na interface. Consultar as APIs e contexto reais, mantendo os diretórios gerenciados pelo sistema isolados dos diretórios privados do downloader. A instalação real ainda não está implementada/validada. O [candidato local b32](versoes/b32.md) prepara inspeção estrutural de tarefas concluídas e diagnóstico explícito de AppInstUtil/BGFT; testes no computador passaram. Em12/12/2026, o diagnóstico físico AppInstUtil/BGFT passou: símbolos, inicialização/consulta/término com retorno zero e repetição em cache; fila e espaço preservados. Instalação real continua pendente, com aprovação de publicação do b32; instalação real e ajustes posteriores ainda exigem teste e nova aprovação. Atualizações dessa etapa permanecem locais até teste e nova aprovação de publicação.

O teste acima de4GiB e sua limpeza estão concluídos: não repetir grandes transferências sem necessidade. Não registrar perda de energia, remoção a quente ou uso prolongado como validados a partir desse ciclo normal.
