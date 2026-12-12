# Otimizações do Minecraft 1.12.2 x Blockland (auditoria de 2026-12-01, lida no código)
| Técnica do MC (referencia/…) | No Blockland | Onde |
|---|---|---|
| Frustum culling por seção 16^3 (ClippingHelper) | SIM | core/frustum.inc, loop/render.inc:382/396 |
| Oclusão por visibilidade (VisGraph/setupTerrain) | SIM (máscara por seção, gCaveOn) | c->visMask/visStamp, render.inc:351 |
| VBO por chunk, upload com orçamento (ChunkRenderDispatcher) | SIM | render/gpu_chunks.inc, PS_UPLOAD |
| Malha em threads, aplicada na thread principal | SIM | core/jobpool.inc, meshDrain (world.inc) |
| Ordem de carga do centro para fora + orçamento por quadro | SIM (adaptativo) | world.inc streamBuildOrder/stream, render.inc:75 |
| Raio de simulação menor que o de render | SIM | world.inc:895 |
| Limite de partículas (MC: 4000) | SIM (1400-1500) | world/mining_sky.inc:154/163, potion_fx.inc:36 |
| Entidades fora da vista não desenham (Render.shouldRender) | SIM | core/frustum.inc entOutView |
| Distância de render automática por FPS | SIM | core/perf.inc gAdaptCut |
| Remalha só do chunk sujo | SIM | c->dirty |
## Conclusão
O culling/streaming/malha já seguem o desenho do MC. O gargalo do latest.log NÃO estava aí: chunks/malha/desenho somam < 40 ms e ~200 ms ficavam no trecho pre-agua -> antes-hud.
**CAUSA ACHADA (patchPerf.12):** `drawBeaconBeams()` (world/beacon_beam.inc) varria TODOS os blocos de TODOS os chunks carregados A CADA QUADRO:
(2*RAD+1)^2 chunks x 16x16x254 chamadas getB/getM = 11-18 milhões de leituras, mesmo sem sinalizador no mundo. Cresce com o nº de chunks (bate com o log:
~220-300 ms com 160 chunks, ~60 ms com 70). Medido no teste: varredura antiga = 12 ms para só 25 chunks (0,48 ms/chunk); nova = 0,037 ms/quadro.
Correção: lista de sinalizadores por chunk em cache (reescaneia só chunk novo/alterado + 1 por quadro, orçamento de 6/quadro). Também corrigido o predicado:
o código procurava (meta&7)==6, que é a CERVEJARIA (brewing.inc); o sinalizador é (meta&7)==2 (redstone.inc).
patchPerf.11 mantém as sondas finas ([SONDA2] com os 3 piores trechos) e as chaves `BL_DIAG=noglass,nobeam,noparts,notags,nomods,nogod,nohand` para confirmar/achar o próximo gargalo.
