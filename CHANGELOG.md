# Histórico de alterações

## 0.3.0 — experimental (2026-12-15)

- Interface reorganizada como loja: categorias laterais, cartões em grade, detalhes e indicadores de conteúdo fictício.
- Fonte proporcional com suavização e suporte aos acentos usados na interface; logo reamostrada.
- Controles atualizados: cima/baixo alternam categorias e esquerda/direita percorrem itens.
- Renderização exercitada em teste local simulado; build PSPDEV e pacote verificados no GitHub Actions. Não houve teste no PPSSPP para esta versão.
- Conteúdo, capas, rede e downloads continuam fictícios ou pendentes; não há jogos incluídos.

## 0.2.0 — experimental (2026-12-15)

- Interface grafica refeita com logo enviada, visual azul/ciano, categorias, lista, painel de destaque e detalhes.
- Icone do aplicativo e pacote de instalacao `NexusPSP.zip` com `NEXUSPSP/EBOOT.PBP`.
- Catalogo continua ficticio; capas exibidas sao graficos genericos, nao capas de jogos. Recursos online e biblioteca continuam pendentes.
- Um usuario relatou que 0.1.0 funcionou, sem plataforma ou teste especificados. 0.2.0 ainda nao foi testada em PPSSPP pela equipe de desenvolvimento.

## 0.1.0 — experimental (2026-12-15)

- Estrutura inicial em C para PSPSDK e empacotamento EBOOT.PBP.
- Interface textual navegável, oito categorias, catálogo fictício offline e detalhes.
- Telas de favoritos e biblioteca explicitamente pendentes; formato proposto para catálogo online.
- Workflow de build e verificação estrutural do PBP.

### Limitações e testes

Capas, rede, downloads, instalação, favoritos persistentes e biblioteca não foram implementados. Não há testes de inicialização ou navegação no PPSSPP disponíveis nesta revisão até serem executados e documentados. O build e a verificação estrutural foram aprovados no GitHub Actions. Inicialização e navegação não foram testadas em emulador.

## 0.4.0 — experimental (2026-12-15)

- Primeira etapa: comparação de versão em segundo plano, HTTPS com certificados e aviso no cabeçalho, sem download nem instalação.
- ZIP inclui certificados necessários para a consulta; publicação da versão após a release.
- Parser de versão testado localmente e no CI. Rede, TLS e inicialização no PPSSPP ainda não foram testados.
