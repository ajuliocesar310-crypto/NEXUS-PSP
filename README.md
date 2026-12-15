# Nexus PSP

**Seu universo PSP, em um só lugar.**

Aplicativo homebrew para PSP, projetado para ser executado a partir da lista de jogos do PPSSPP. O objetivo futuro é uma loja de conteúdo autorizado; não é um aplicativo Android, site ou extensão do menu nativo do emulador.

## Estado atual: protótipo experimental em desenvolvimento

- Interface gráfica inspirada em lojas de console, com fonte suavizada, navegação lateral, cartões ilustrativos e detalhes de itens.
- Catálogo offline compilado, contendo **apenas exemplos fictícios**, sem arquivos de jogos ou direitos de distribuição associados. Novidades reúne esses exemplos, não notícias reais.
- Favoritos e biblioteca são telas identificadas como pendentes. A consulta experimental da versão tenta conexão HTTPS em segundo plano. Capas, configurações, pesquisa, catálogo online, download, assinatura e instalação de atualizações **não estão implementados**.
- `catalog/example.json` é uma proposta de formato para o futuro; o aplicativo ainda não a lê.

Um usuário relatou que a versão 0.1.0 funcionou; plataforma e testes específicos não foram informados. A versão 0.4.0 ainda não foi testada em PPSSPP pela equipe de desenvolvimento. Compatibilidade com PSP físico também não foi testada. Consulte a release correspondente para resultados específicos; não há garantia de funcionamento até o teste real.

## Controles

Cima/baixo selecionam a categoria; esquerda/direita selecionam o item; X abre detalhes e O volta. Novidades é a tela inicial e reúne os exemplos fictícios. Use o comando do emulador para sair.

## Instalação quando houver build disponível

1. Baixe `NexusPSP.zip` da release oficial ou do artefato do GitHub Actions.
2. Extraia a pasta `NEXUSPSP` do ZIP para `PSP/GAME/` no armazenamento utilizado pelo PPSSPP. O caminho final deve ser `PSP/GAME/NEXUSPSP/EBOOT.PBP`. Mantenha `ca-bundle.pem` na mesma pasta: ele é necessário para verificar o certificado HTTPS. O EBOOT avulso sem esse arquivo continua abrindo, mas a consulta de atualização falhará.
3. Abra a lista de jogos do PPSSPP e selecione Nexus PSP.

Um artefato de CI é uma compilação de desenvolvimento, não uma release oficial.

## Compilação

Instale PSPDEV/PSPSDK e disponibilize `psp-config` e as ferramentas PSP no `PATH`. Na raiz execute:

```sh
make
python3 tools/validate_pbp.py EBOOT.PBP
python3 tools/package.py
```

O verificador inspeciona cabeçalho, offsets, PARAM.SFO e assinatura do executável, mas não prova que o programa inicia. O workflow `PSP build` usa a imagem oficial `pspdev/pspdev`, valida o arquivo e publica um artefato de CI. Uma release oficial só deve ser publicada após build bem-sucedido e documentação honesta dos testes e limitações. Consulte [CONTRIBUTING.md](CONTRIBUTING.md).

## Organização

`assets/` contém a logo enviada e o ícone; `src/` contém interface e catálogo; `catalog/` documenta a proposta online; `tools/` contém o verificador PBP; `.github/workflows/` automatiza a compilação. Histórico em [CHANGELOG.md](CHANGELOG.md).

## Conteúdo e licença

O código está sob [MIT](LICENSE). Apenas conteúdo legalmente redistribuível ou autorizado deve integrar o catálogo real; direitos de terceiros não são concedidos por esta licença. Nexus PSP é independente e não é afiliado à Sony ou ao PPSSPP.

A tela usa a resolução nativa do PSP (480 × 272); a fonte é suavizada, mas a nitidez final depende da escala e dos filtros escolhidos no PPSSPP. A fonte DejaVu Sans foi usada para gerar os glifos, conforme a licença em `assets/DEJAVU-LICENSE.txt`; `tools/generate_font.py` permite regenerá-los com Pillow.

## Consulta de atualização experimental

Ao iniciar, o aplicativo tenta consultar em segundo plano uma versão pública via HTTPS; veja [update/README.md](update/README.md). O indicador pode mostrar `Buscando atualização...`, `Versão atualizada`, `Atualização: x.y.z` ou `Sem consulta online`. A consulta não baixa nem instala arquivos e ainda não foi testada no PPSSPP. Essa informação de versão não é uma assinatura de atualização. Instale novas versões manualmente pelo ZIP até existir um atualizador autenticado e seguro.
