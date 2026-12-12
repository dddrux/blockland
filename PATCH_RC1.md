# patch RC1
Cole por cima da raiz do projeto. Nada e removido; so arquivos novos/alterados.
- mobs: alturas/velocidades fieis (vaca 1.4, aldeao 1.95, lula .8, illagers, urso) + testes/ferramentas de auditoria
- terreno: tabela de decoracao por bioma (inerte ate ser usada), pantano (worldgen/terrain112) + testes
- sombras projetadas de mobs/jogadores (F7 / botao do sol; BL_ENT_CAPSULE=1 volta ao antigo). Terreno no GLES Android: NAO incluso
- tests/test_stream.cpp: usleep contra falso negativo
NAO incluidos de proposito (mais antigos que seu jogo, causariam regressao): ckpt-perf12, ckpt-build1
Conhecido: test_mobfix (inW > 1400) ja falhava antes do patch.
