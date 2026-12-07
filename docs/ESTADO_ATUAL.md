# Estado atual e próximos passos

Versão atual: **0.1.18/b19**, firmware 12.52, Hen Loader LP v1.0 / GoldHEN 2.4b18.7. O usuário confirmou navegação na TV/controle e autorizou esta atualização em 7 de dezembro de 2026. A autorização cobre a atualização b19; alterações posteriores continuam sujeitas a teste e aprovação próprios.

| Área | Estado e alcance da evidência |
| --- | --- |
| Instalar e abrir o gerenciador em PKG | Confirmado pelo usuário até b19 |
| Interface e navegação no próprio PS4 | Confirmadas pelo usuário no b19; API informou vídeo/controle sem erro |
| Qualidade visual da interface nativa | Imagem pixelada relatada pelo usuário; polimento adiado |
| HTTP com conexões simultâneas | Validado antes da interface; testes de regressão locais passaram no b19 |
| HTTPS e SHA-256 | Validados no b17; teste físico após a integração gráfica ainda não registrado |
| Espaço e escrita simultâneos | Validados no b17; API do b18 confirmou consulta de espaço; testes locais do b19 passaram |
| Pausa, retomada e recuperação após reabrir | Validadas no console antes do b19; regressões locais passaram |
| Operações de arquivos pela rede | Validadas antes do b19; regressões locais passaram; interface nativa de arquivos é somente leitura/navegação |
| Catálogo persistente no console e envio pela web | Implementados no b19 e testados localmente; teste físico detalhado pendente |
| Teclado próprio e confirmação de download na TV | Implementados; testes locais passaram; usuário confirmou navegação geral, não cada operação |
| HD em armazenamento estendido do PS4 | Próxima etapa solicitada; ainda sem suporte no Caramelo |
| Pendrive/HD comum em exFAT ou FAT32 | Ainda pendente |
| Extração e instalação de outros PKGs | Ainda pendentes |
| Segundo plano, repouso, arquivos muito grandes e uso prolongado | Ampliar implementação/validação antes de prometer suporte |

A tela preta do b18 decorria da ausência de renderizador. O b19 usa VideoOut, Pad e UserService com desenho próprio em C; a navegação física foi confirmada pelo usuário. Quadros submetidos na API são diagnósticos e, isoladamente, não comprovam a imagem no HDMI. O relato do usuário é a evidência da tela funcionando.

A imagem pixelada é uma limitação conhecida, não uma regressão de navegação confirmada. Ainda não há diagnóstico físico que isole sua causa: o código usa framebuffer 1920 × 1080 e atlas raster de fontes, com escalonamento. Melhorias de tipografia, filtragem e navegação foram deixadas para depois por solicitação do usuário.
