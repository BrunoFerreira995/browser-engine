# Milestone: acessar o Google

Status: **em progresso** · Bloqueadores: eventos nativos de teclado/mouse, integração de cookies e JavaScript completo se o fluxo exigir APIs fora do sandbox restrito.

## Objetivo

Permitir que o navegador abra `https://www.google.com`, valide a conexão, carregue a página inicial, aplique o HTML/CSS básico e permita interação mínima com o campo de pesquisa.

Este milestone significa compatibilidade funcional de um fluxo controlado; não significa compatibilidade geral com toda a Web.

## Dependências

- [x] Implementar TLS/HTTPS com validação de certificados usando OpenSSL.
- [x] Adicionar resolução DNS básica via `getaddrinfo`.
- [x] Evoluir DNS para política de rede robusta, timeouts canceláveis e mensagens categorizadas.
- [x] Suportar redirects HTTP e headers comuns.
- [x] Validar redirects HTTPS depois que TLS estiver disponível.
- [x] Implementar parsing HTML/CSS básico e referências de caracteres do núcleo.
- [x] Suportar CSS externo, estilos relevantes e layout básico de formulários.
- [x] Implementar input de texto, foco, teclado-like e submissão GET de formulário.
- [x] Adicionar sandbox JavaScript restrito para o fluxo controlado.
- [x] Definir limites de privacidade, cookies e armazenamento em memória por origem.
- [ ] Integrar CookieJar ao processamento de `Set-Cookie` e aos cabeçalhos de requisição.

## Ordem de implementação

1. Integrar cookies de sessão, política de origem e cache mínimo para recursos da mesma navegação.
2. CSS externo e carregamento de recursos referenciados pela página.
3. Form controls, foco e teclado no backend nativo de eventos.
4. JavaScript sandbox apenas se o fluxo de pesquisa selecionado realmente depender dele.

Cada item deve terminar com uma fixture local determinística, um teste de erro e um critério de segurança. O acesso ao Google não deve ser usado como teste obrigatório de CI.

## Entregas

1. Navegação para `https://www.google.com` sem desabilitar validação TLS.
2. Página de erro útil para DNS, TLS, timeout, bloqueio de rede e conteúdo incompatível.
3. Carregamento de recursos HTTPS necessários, respeitando limites de tamanho e tempo.
4. Renderização determinística de uma fixture local que reproduza o fluxo de pesquisa.
5. Campo de pesquisa focável e editável.
6. Submissão de uma pesquisa de teste e navegação para a resposta.
7. Logs redigidos, sem exibir cookies, credenciais ou conteúdo sensível por padrão.

## Critérios de aceite

O fluxo local pode ser executado com `scripts/browser.sh test`. A tentativa opcional de rede usa `scripts/browser.sh google`.

- [ ] Em uma máquina configurada para rede, `./build/browser-engine --open https://www.google.com` conclui ou mostra um erro categorizado.
- [ ] A cadeia de certificados é validada; não existe modo global de “ignorar TLS”.
- [ ] O navegador não trava durante DNS, TLS, carregamento ou scripts.
- [ ] O teste usa fixtures locais para parser, CSS, layout e formulário; a Internet não é dependência do CI.
- [ ] Um teste de integração opcional documenta o acesso real e pode ser desabilitado em ambientes sem rede.
- [ ] O fluxo de pesquisa funciona com teclado e mouse quando a camada nativa de eventos estiver conectada.

## Estado atual

O milestone continua bloqueado por eventos nativos de teclado/mouse, integração de cookies e JavaScript completo se necessário. Os limites de privacidade já existem: cookies e armazenamento são de sessão, isolados por origem e não persistem em disco. O sandbox restrito cobre apenas o fluxo controlado; HTTPS usa OpenSSL com validação obrigatória de CA e hostname.
