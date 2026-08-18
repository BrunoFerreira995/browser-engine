# Privacidade, cookies e armazenamento

A fundação aplica uma política conservadora, por origem (`scheme://host:port`):

- cookies são mantidos somente em memória durante a execução;
- cada cookie tem limite padrão de 4 KiB;
- o conjunto total de cookies tem limite padrão de 64 KiB;
- cookies de terceiros são bloqueados por padrão;
- o armazenamento de origem é isolado e limitado a 5 MiB por origem;
- nenhum cookie ou armazenamento é gravado em disco;
- `allow_persistent_storage` permanece `false` até existir uma implementação explícita de consentimento, expiração e limpeza.

`CookieJar` já rejeita cookies inválidos, grandes ou de terceiros. `OriginStorage` oferece uma área de sessão em memória com limite por origem. A integração desses componentes ao processamento de `Set-Cookie`, cabeçalhos de requisição e APIs de página é uma etapa posterior; não há persistência implícita.

Os limites podem ser ajustados em `config/browser.conf`, e também são validados pela política Prolog. Valores recomendados não excedem 4 KiB por cookie, 1 MiB de cookies totais e 50 MiB de armazenamento por origem.
