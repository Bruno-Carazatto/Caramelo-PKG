# Distribuição e retenção local

B56/0.1.55 aprovado somente para Git em18/12/2026,expressamente sem publicar PKG em Releases. PKG local é o build especial --folder-navigation-fixture;reprodução exige essa flag. Conservar artefatos locais b55/b56,última Release b50. Cada futura Release depende de autorização específica.

B55/0.1.54 aprovado somente para Git em18/12/2026,expressamente sem PKG em Releases. Conservar artefatos locais b54/b55;última Release continua b50. Cada futura Release exige autorização específica,independente de aprovação de código.

B54/0.1.53 aprovado somente para Git em18/12/2026,expressamente sem publicar PKG em Releases. Conservar PKG/fonte/checksums locais;última Release continua b50. Cada futura Release exige autorização específica,independente de aprovação de código.

B53/0.1.52 aprovado somente para Git em18/12/2026, expressamente sem publicar PKG em Releases. Preservar PKG/fonte/checksums locais. Última Release continua b50; futuras Releases exigem autorização específica.

B52/0.1.51 aprovado somente para Git em18/12/2026, com instrução expressa de não publicar PKG em Releases. Preservar PKG/fonte/checksums localmente; última Release é b50. Código aprovado não autoriza anexos, draft, Packages ou nova tag de distribuição.

## Regra vigente — 18/12/2026

Publicar código/documentação aprovados no Git é separado de publicar PKG. Antes de criar/publicar uma Release (inclusive rascunho remoto ou anexos), perguntar se o usuário autoriza, com versão/arquivos concretos preparados. Autorização de atualizar GitHub, teste ou instalação do PKG não libera upload de binários. B51 foi aprovado para Git sem Release. Preservar PKG/fonte/checksums locais do b51; última Release permanece b50. Autorizações antigas abaixo são históricas e não liberam futuras Releases.


A partir do b40, utilizar GitHub Releases para PKGs próprios aprovados: notas da versão, PKG, fonte correspondente sanitizada e SHA256SUMS. Código e documentação permanecem no Git; não adicionar binários de PKG ao histórico. Packages atende registries de dependências e não é o formato escolhido para este instalador.

Publicar como versão de teste/pré-lançamento enquanto existirem limites funcionais. Nenhum upload automático de versão futura: primeiro teste físico e aprovação explícita. Falhas históricas permanecem na documentação; não anunciar builds que falharam como recomendados. Verificar tamanho/hash do anexo remoto antes de remover a cópia local. Fonte deve corresponder ao código do PKG e preservar licenças, com evidências públicas sanitizadas.

Manter código, Git oficial, JSON/logs de evidência, imagens essenciais em PNG, PKG atual, versão aprovada anterior para retorno e fixtures próprias necessárias. Limpar runtimes extraídos/objetos/executáveis regeneráveis, PPMs após conversão sem perda para PNG, snapshots de publicação redundantes e payloads de testes sintéticos quando o hash estiver preservado. Registrar manifesto local antes da limpeza. Não apagar PKGs históricos ainda não enviados/verificados como se já houvesse backup remoto. Não apagar arquivos do console nesta manutenção local.

Referências: [Releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases), [GitHub Packages](https://docs.github.com/en/packages/learn-github-packages/introduction-to-github-packages).

Primeira Release: [v0.1.39-b40](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.39-b40),4 anexos com download/hash conferidos. [Evidência](resultados/github-b40-release.json). Limpeza local liberou985321472bytes, preservando código, logs, imagens em PNG e todos os PKGs. [Resumo](resultados/manutencao-local-2026-12-12.json).


Release b43: [v0.1.42-b43](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.42-b43), publicada como pré-lançamento após aprovação explícita. PKG próprio testado, fonte sanitizada do commit0cc90fa, notas e SHA256SUMS:4 anexos baixados e hashes/tamanhos conferidos. Tag aponta ao mesmo commit; nenhuma alteração de src após o teste. [Evidência](resultados/github-b43-release.json). A origem21 no PS4 permanece preservada para a próxima etapa.

## Publicação b44 concluída

Código2ec4aa4 e [Release v0.1.43-b44](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.43-b44) publicados após aprovação. Tag aponta ao código aprovado; quatro anexos baixados e tamanhos/SHA-256 conferidos: PKG próprio, fonte sanitizada correspondente, notas e checksums. b43 preservado para retorno. [Manifesto](resultados/github-b44-release.json). Nenhuma limpeza do console nesta publicação.

## Publicação b45/b46 confirmada — 15/12/2026

Código cf559ba e Release v0.1.45-b46 publicados; tag aponta ao mesmo código. Seis anexos baixados e tamanho/SHA-256 conferidos: PKG/fonte b46 atuais, PKG/fonte b45 históricos, notas e checksums. B44 preservado para retorno. Nenhuma alteração de runtime após teste, nenhuma modificação de arquivos do PS4 nesta publicação. [Manifesto verificado](resultados/github-b46-release.json). Resultados publicados no alcance de cada ensaio; versões futuras continuam exigindo teste e aprovação próprios.

## Publicação b47 concluída — 15/12/2026

Código59f8571 e Release v0.1.46-b47 publicados. Tag aponta ao código aprovado; quatro anexos baixados e tamanho/SHA-256 conferidos: PKG próprio, fonte correspondente sanitizada, notas e checksums. B46 preservado para retorno. Nenhum dado do PS4 alterado nesta publicação. [Manifesto](resultados/github-b47-release.json). Próximas mudanças continuam locais até novo teste/aprovação.

## Publicação b48 concluída — 15/12/2026

Código a546fcb e [Release v0.1.47-b48](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.47-b48) publicados após aprovação explícita. Tag aponta ao código aprovado; quatro anexos baixados e tamanhos/SHA-256 conferidos: PKG próprio, fonte correspondente sanitizada, notas e checksums. [Manifesto verificado](resultados/github-b48-release.json). B47 preservado para retorno. Nenhum dado do PS4 alterado nesta publicação; próximas mudanças permanecem locais até novo teste/aprovação.

## Publicação b49 concluída — 16/12/2026

Código 9624c84 e [Release v0.1.48-b49](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.48-b49) publicados após aprovação explícita. Tag aponta ao código aprovado; quatro anexos baixados e tamanho/SHA-256 conferidos: PKG próprio, fonte correspondente sanitizada, notas e checksums. [Manifesto verificado](resultados/github-b49-release.json). B48 preservado para retorno. Nenhum dado do PS4 alterado nesta publicação; próximas mudanças ficam locais até novo teste/aprovação.

## Publicação b50 concluída — 16/12/2026

Código 5026ad4 e [Release v0.1.49-b50](https://github.com/Bruno-Carazatto/Caramelo-PKG/releases/tag/v0.1.49-b50) publicados após aprovação explícita. Tag aponta ao código aprovado; quatro anexos baixados e tamanho/SHA-256 conferidos: PKG próprio, fonte correspondente sanitizada, notas e checksums. [Manifesto verificado](resultados/github-b50-release.json). B49 preservado para retorno. Nenhum dado do PS4 alterado nesta publicação; próximas mudanças ficam locais até novo teste/aprovação.

## Publicação b51 concluída somente no Git — 18/12/2026

Código/evidências e decisões de escopo publicados no commitf845814. Nenhuma Release/tag de distribuição criada, nenhum PKG enviado. Última Release continua b50; PKG/fonte/checksums b51 mantidos localmente. [Registro verificado](resultados/github-b51-publicacao.json). Futuras Releases exigem pergunta/autorização específica; mudanças seguintes exigem teste/aprovação próprios para Git.
