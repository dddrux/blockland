# patchShader.5 (acumulativo: inclui patchShader.4)
Colar por cima da raiz do projeto (mantem os caminhos):
- src/render/sky_cycle.inc (PC): sombra do sol com PCF 2D em 3 faixas: <32 blocos 3 amostras, 32-64 duas, >64 uma; linha de amostras gira por pixel; raio continuo na troca de faixa (antes: >32 = 1 amostra, bordas em degraus).
- src/platform/glesnative.inc (celular): dither de 1 nivel na neblina (so highp). O celular nao tem mapa de alturas do sol, entao nao tem sombra projetada.
Conferir (VIS): bordas de sombra de 32 a 64 blocos mais macias; sem ruido granulado; FPS no PC igual ou parecido (mais 1 amostra nessa faixa).
Testado: tools/t.sh syntax OK. Jogo nao executado.
