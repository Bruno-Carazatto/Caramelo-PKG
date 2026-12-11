# Aprendizados do projeto

## Validar em camadas

Compilar e passar em pkg_validate não comprovou a abertura no console. A sequência útil foi pacote, executável mínimo, notificação, servidor, metadados, escrita, download, retomada e comparação de bytes. O diagnóstico b3 manteve o mesmo executável para isolar a mudança de empacotamento.

## Manter hipóteses separadas de resultados

right.sprx, ordem de inicialização TLS, troca isolada de euid e restauração dos quatro IDs não resolveram todos os sintomas. Esses ajustes permanecem registrados como tentativas, sem reescrever o histórico como se sempre tivessem funcionado.

## Conferir a ABI e as implementações reais

statvfs retornava sem preencher os dados; realpath dependia de mecanismos indisponíveis; o primeiro typedef de mode_t deslocava struct stat. Conferir cabeçalhos, código da libc, offsets e um arquivo de tamanho conhecido foi mais útil do que confiar apenas no retorno de sucesso.

## Permissões adicionais podem causar regressões

O contexto concedido pelo GoldHEN removeu escrita e acesso à lista de CAs em combinações anteriores. O b17 preserva os campos originais e seleciona uma configuração somente quando escrita, espaço e enumeração de CAs passam juntos. No console, o perfil 1 usou as capacidades concedidas e preservou os demais campos originais.

## Medir integridade e segurança de verdade

Progresso de 100% e tamanho correto não bastaram para declarar integridade. A leitura independente pelo FTP confirmou SHA-256. A recusa de certificado autoassinado e um HTTPS válido posterior confirmaram o comportamento de TLS sem ignorar certificados.

## Preservar testes e decisões

Cada versão deve registrar o problema, a hipótese, a alteração, o teste, o resultado e a regressão. A próxima interface deve partir da referência visual do usuário. Publicação futura exige teste e aprovação explícita dele.

## A página web não é a tela do aplicativo

B18 já tinha a composição aprovada e servia os recursos, mas não inicializava uma superfície de vídeo. B19 acrescentou VideoOut/Pad/UserService, renderização própria e controle; o usuário confirmou navegação física. Testar DOM ou envio de quadros não substitui ver a TV e usar o controle.

## Diagnóstico e acabamento têm evidências distintas

B19 registrou falhas de vídeo/controle sem bloquear o servidor e passou em testes simulados. A imagem pixelada foi detectada pelo usuário no hardware. Não converter isso em causa comprovada de escala da TV ou do atlas sem isolar as variáveis. O usuário aprovou o avanço funcional e adiou o acabamento.

## Identificar a fonte certa e preservar limites de estudo

O nome de um arquivo PKG não basta para certificar sua versão ou motor. A inspeção de cópias confirmou componentes de Unity, SDL e Piglet em referências distintas. Uma falha do leitor PFS não prova que o aplicativo esteja corrompido. A presença de strings é evidência de componentes, não de todo o fluxo de execução.


## Armazenamento estendido, b20–b23

FTP e aplicativo podem ter visões diferentes do mesmo caminho. A captura absoluta inicial validou o HD no b23; a abertura relativa também falhou em um controle interno. Não atribuir EINVAL exclusivamente a permissões do HD. Declarar um syscall na SDK não prova suporte/contexto correto no firmware.

Um descritor retido pode consultar contadores sem demonstrar conexão atual após remoção. No b23 esse modo é somente diagnóstico e bloqueia escrita antes de criar pastas/arquivos. Contadores corretos não validam downloads externos. Diferenciar posição fixa de sondagem de disco efetivamente detectado.


## Bootstrap absoluto e proprietário b24–b27

Erro em open ponto interrompeu a tentativa de salvar cwd antes de qualquer IO externo. Não presumir suporte de caminho relativo a partir de absoluto. UID0 concedido e UID1 do aplicativo não são intercambiáveis no filesystem do console: a pasta privada deve ser continuada por seu proprietário. B27 confirmou IO com IDs originais/visão global temporária e restauração anterior ao contexto de execução. Esse resultado não valida escrita concorrente com workers, download ou TLS de rede.


## Descritor reservado em execução b28

O arquivo aberto com IDs originais/visão global pode permanecer acessível pelo descritor após restaurar o perfil funcional. HTTP externo16MiB/hash e HTTPS interno passaram. Isso não prova que abrir novos nomes externos em execução funcione: o b28 usa um arquivo reservado por abertura. Integrar fila normal exige múltiplos destinos persistentes, espaço e retomada, mantendo isolamento e sem troca global de contexto com workers ativos.
