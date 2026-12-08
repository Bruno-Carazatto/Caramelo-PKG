# Estado atual e próximos passos

Versão atual: **0.1.22/b23**, firmware 12.52, Hen Loader LP v1.0 / GoldHEN 2.4b18.7. O usuário confirmou navegação nativa no b19 e capacidade do HD estendido no b23. Em 8 de dezembro de 2026 autorizou a publicação do código até b23 e dos registros correspondentes. A autorização não cobre alterações futuras nem transforma consulta de capacidade em validação de escrita externa.

| Área | Estado e alcance da evidência |
| --- | --- |
| Instalar e abrir o gerenciador em PKG | Confirmado pelo usuário até b23 |
| Interface e navegação no próprio PS4 | Confirmadas pelo usuário no b19; API informou vídeo/controle sem erro |
| Qualidade visual da interface nativa | Imagem pixelada relatada pelo usuário; polimento adiado |
| HTTP com conexões simultâneas | Validado antes da interface; testes de regressão locais passaram no b19 |
| HTTPS e SHA-256 | Validados no b17; teste físico após a integração gráfica ainda não registrado |
| Espaço e escrita simultâneos | Validados no b17; API do b18 confirmou consulta de espaço; testes locais do b19 passaram |
| Pausa, retomada e recuperação após reabrir | Validadas no console antes do b19; regressões locais passaram |
| Operações de arquivos pela rede | Validadas antes do b19; regressões locais passaram; interface nativa de arquivos é somente leitura/navegação |
| Catálogo persistente no console e envio pela web | Implementados no b19 e testados localmente; teste físico detalhado pendente |
| Teclado próprio e confirmação de download na TV | Implementados; testes locais passaram; usuário confirmou navegação geral, não cada operação |
| HD em armazenamento estendido do PS4 | b23: leitura de capacidade por descritor preservado confirmada pelo usuário e API; escrita/downloads externos continuam bloqueados |
| Abertura relativa de diretórios | b21–b23 retornam EINVAL; controle interno também falha. Causa ainda não comprovada |
| Segundo cartão de HD estendido | É uma posição fixa de sondagem; ext1 ausente foi exibido como erro genérico. Classificação pendente |
| Pendrive/HD comum em exFAT ou FAT32 | Ainda pendente |
| Extração e instalação de outros PKGs | Ainda pendentes |
| Segundo plano, repouso, arquivos muito grandes e uso prolongado | Ampliar implementação/validação antes de prometer suporte |

A tela preta do b18 decorria da ausência de renderizador. O b19 usa VideoOut, Pad e UserService com desenho próprio em C; a navegação física foi confirmada pelo usuário. Quadros submetidos na API são diagnósticos e, isoladamente, não comprovam a imagem no HDMI. O relato do usuário é a evidência da tela funcionando.

A imagem pixelada é uma limitação conhecida, não uma regressão de navegação confirmada. Ainda não há diagnóstico físico que isole sua causa: o código usa framebuffer 1920 × 1080 e atlas raster de fontes, com escalonamento. Melhorias de tipografia, filtragem e navegação foram deixadas para depois por solicitação do usuário.


## Próxima etapa após a publicação b23

Investigar a operação relativa com controles equivalentes, preservar TLS/escrita/espaço internos e corrigir a apresentação do volume ausente. Não ampliar raízes de operações de arquivos para os diretórios de aplicativos do sistema. Um descritor retido não confirma conexão atual do dispositivo e não pode autorizar escrita. Futuras alterações permanecem locais até teste e aprovação.
