# Consulta experimental de versão

A partir de 0.4.0 o app tenta uma consulta HTTPS, em segundo plano, ao arquivo `latest.txt` deste diretório no branch `arena/1be69006-nexus-psp` via `raw.githubusercontent.com`. Esse arquivo público contém somente a versão mais recente em `MAJOR.MINOR.PATCH` (sem sufixo), seguida de quebra de linha. A consulta é informativa: ela não baixa, verifica, nem instala o aplicativo. Não é uma forma de autenticar binários. A verificação de assinatura e a instalação segura são trabalhos futuros obrigatórios.

Após gerar e publicar uma release experimental, o workflow de release atualiza `latest.txt` nesse branch; não modifica o arquivo se o build falhar. O arquivo pode demorar a aparecer por causa de cache. Ao migrar ou apagar esse branch será necessário migrar o endpoint antes, caso contrário a consulta deixa de funcionar. O endpoint não é GitHub Pages. Tentou-se habilitar Pages, mas a integração não tinha permissão administrativa para isso.

O ZIP inclui `ca-bundle.pem` com raízes ISRG, DigiCert e GlobalSign extraídas do pacote de certificados do sistema de build de desenvolvimento em 2026-12-15. Instale-o junto ao EBOOT em `PSP/GAME/NEXUSPSP/`; não substitua por certificados não confiáveis. O conjunto precisará de manutenção quando os certificados mudarem. A consulta usa libcurl/mbedTLS com validação de nome e certificado; ela não desabilita as verificações.

A conexão usa o perfil PSP de rede 1; o suporte a HTTPS, certificados, resolução de nomes e acesso à rede variam por PPSSPP/PSP e não foram validados no emulador. Sem conexão, certificado compatível ou metadata disponível, o aplicativo mostra "Sem consulta online". O menu continua utilizável. Reinicie para tentar de novo. Uma versão mais antiga não é considerada atualização. Atualizações continuam sendo instaladas manualmente via ZIP da release.

Na publicação inicial de 0.4.0, o build e a release passaram, mas a etapa automatizada de publicação do arquivo falhou. O arquivo foi publicado separadamente; a automação foi alterada para usar a API do GitHub e ainda precisa ser validada em uma próxima release.
