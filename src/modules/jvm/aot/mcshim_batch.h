// patchJVM.15: ganchos do lote 1 (tools/lote.sh 1) - Guava/Log4j usados por varios mods.
inline void initMcBatch() {
    N_("com/google/common/collect/ImmutableMap$Builder.<init>()V", [](V* a) { if (a[0].a) a[0].a->f["m"].a = mk("com/google/common/collect/ImmutableMap"); return V(); });
    N_("com/google/common/collect/ImmutableMap$Builder.put(Ljava/lang/Object;Ljava/lang/Object;)Lcom/google/common/collect/ImmutableMap$Builder;", [](V* a) { if (a[0].a && a[2].a && a[3].a) a[0].a->f["m"].a->f[toStr(a[2].a)] = a[3]; return a[0]; });
    N_("com/google/common/collect/ImmutableMap$Builder.build()Lcom/google/common/collect/ImmutableMap;", [](V* a) { return a[0].a ? a[0].a->f["m"] : V(); });
    N_("com/google/common/collect/ImmutableMap.builder()Lcom/google/common/collect/ImmutableMap$Builder;", [](V*) { return va(mk("com/google/common/collect/ImmutableMap$Builder")); });
    N_("org/apache/logging/log4j/LogManager.getLogger(Ljava/lang/String;)Lorg/apache/logging/log4j/Logger;", [](V*) { return va(mk("org/apache/logging/log4j/Logger")); });
    nop("org/apache/logging/log4j/Logger.info(Ljava/lang/String;)V");
    nop("org/apache/logging/log4j/Logger.warn(Ljava/lang/String;)V");
    nop("org/apache/logging/log4j/Logger.error(Ljava/lang/String;)V");
    nop("org/apache/logging/log4j/Logger.debug(Ljava/lang/String;)V");
}
