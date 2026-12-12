patchAO.1 + patchShader.1
- sky_cycle.inc / glesnative.inc: ambiente das sombras levemente azulado (0.027/0.030/0.038); agua do celular: onda fina so a <36 blocos (mais leve)
- world.inc: AO so por cubo inteiro (aoCube; escada/laje nao escurecem, como o MC); diagonal do quad pelo par mais claro (sem vinco na face)
Conferir no jogo (VIS): linha nas arestas some? cantos/paredes parecem o MC? sombras azuladas ok?
AINDA FALTA: src/world/world.inc (seam: se a linha persistir, dizer onde: topo/lateral/longe)
