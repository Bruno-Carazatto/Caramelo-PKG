# Estudo inicial de aplicativos instalados — 16/12/2026

Investigação local após publicação aprovada do b50. Somente listagens FTP e leitura de1076bytes do param.sfo do próprio CRML00004; nenhum PKG de terceiros baixado, banco editado ou aplicativo instalado/removido. Endereços reais/listas privadas ficam em rascunhos locais, fora da publicação.

## Observações no console

FTP leu13 diretórios com formato TITLE_ID em /user/app e31 em /mnt/ext0/user/app. Metadados internos não têm a mesma contagem:16 em /system_data/priv/appmeta e13 em /user/appmeta; external tem31. Isso não prova quais títulos estão registrados ou removidos, nem que todo diretório contenha um aplicativo íntegro. Os próprios CRML00003/CRML00004 e PSDM00004 foram encontrados no app externo. Metadados de CRML00004 foram encontrados em /system_data/priv/appmeta/external; leitura pequena confirmou TITLE_ID CRML00004, título Caramelo - Teste PKG 5 GiB, APP_VER1.00/CATEGORYgd.

Não usar appmeta como prova única de instalação. A presença de app.pkg também não confirma registro, licença, disponibilidade do HD ou abertura. Nenhum banco do sistema foi aberto nesta investigação; novos ensaios no aplicativo ainda precisam de teste físico.

## Consulta de referência

[PS4 Plugins Manager](https://github.com/aidam1980/ps4-plugins-manager), licença MIT. Estudado games.cpp no commit8fdd17143ece2caa6a0e7a868995f699abbcc2c9: [metadados](https://github.com/aidam1980/ps4-plugins-manager/blob/8fdd17143ece2caa6a0e7a868995f699abbcc2c9/PS4PluginEditor/games.cpp#L230) e [fallback appmeta](https://github.com/aidam1980/ps4-plugins-manager/blob/8fdd17143ece2caa6a0e7a868995f699abbcc2c9/PS4PluginEditor/games.cpp#L518). Essa referência consulta raízes de aplicativos e trata appmeta como alternativa porque metadados podem permanecer. Código não foi executado nem copiado para Caramelo; caminhos e distinção de evidências orientaram a implementação própria. [Itemzflow](https://github.com/LightningMods/Itemzflow), GPL3, consultado como referência de gerenciador, sem importação de código.

## Passo local b51

Capturar candidatos dos três diretórios fixos durante o contexto SDK de inicialização já existente, antes de restaurar visão/perfil e iniciar workers; não mudar credenciais/namespace durante uso. Inspecionar somente cabeçalho/tabela/PARAM.SFO de app.pkg com leitor existente do Caramelo e limites de leitura, sem modificar esse parser validado. Lista imutável até reabrir,128 candidatos/512 entradas por raiz, no máximo128KiB/256 chamadas de leitura por pacote. Categorizar origem, duplicação de TITLE_ID, metadados legíveis/indisponíveis e erros de consulta.

B51 é diagnóstico inicial e mantém registration=not_checked. Depois de validar captura/isolamento no console, projetar confirmação serializada por API do sistema, respeitando o instalador e distinguindo presença física/registro/abertura. Não alegar catálogo completo ou sistema reconhecido nesta etapa. Captura pode alongar a abertura; latência e compatibilidade física ainda não medidas. Nenhuma exclusão/instalação/atualização/reconstrução de banco no novo inventário.
