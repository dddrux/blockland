// patchJVM.16: ganchos recorrentes levantados nos 12 lotes (tools/lote.sh).
// Semantica minima correta: encadeamento devolve 'this', leitura devolve neutro, render e log sao no-op.
inline void initMcAll() {
    // Netty ByteBuf (encadeia this)
    for (auto s : {"io/netty/buffer/ByteBuf.writeInt(I)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeBoolean(Z)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeByte(B)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeLong(J)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeFloat(F)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeDouble(D)Lio/netty/buffer/ByteBuf;",
                   "io/netty/buffer/ByteBuf.writeBytes([B)Lio/netty/buffer/ByteBuf;"}) nop(s);
    N_("io/netty/buffer/ByteBuf.readInt()I", [](V*) { return vi(0); });
    N_("io/netty/buffer/ByteBuf.readBoolean()Z", [](V*) { return vi(0); });
    N_("io/netty/buffer/ByteBuf.readLong()J", [](V*) { return vj(0); });
    N_("io/netty/buffer/ByteBuf.readFloat()F", [](V*) { return vd(0); });
    N_("io/netty/buffer/ByteBuf.readDouble()D", [](V*) { return vd(0); });
    N_("io/netty/buffer/ByteBuf.readByte()B", [](V*) { return vi(0); });
    // Gson
    N_("com/google/gson/JsonObject.has(Ljava/lang/String;)Z", [](V* a) { return vi(a[0].a && a[0].a->f.count(toStr(a[1].a))); });
    N_("com/google/gson/JsonObject.get(Ljava/lang/String;)Lcom/google/gson/JsonElement;", [](V* a) { Obj* o = a[0].a ? a[0].a->f[toStr(a[1].a)].a : nullptr; return va(o ? o : mk("com/google/gson/JsonElement")); });
    N_("com/google/gson/JsonObject.add(Ljava/lang/String;Lcom/google/gson/JsonElement;)V", [](V* a) { if (a[0].a && a[2].a) a[0].a->f[toStr(a[1].a)] = a[2]; return V(); });
    N_("com/google/gson/JsonElement.getAsString()Ljava/lang/String;", [](V*) { return va(str("")); });
    N_("com/google/gson/JsonElement.isJsonPrimitive()Z", [](V*) { return vi(0); });
    // Log4j (sobrescritas com Throwable/Object)
    nop("org/apache/logging/log4j/Logger.error(Ljava/lang/String;Ljava/lang/Throwable;)V");
    nop("org/apache/logging/log4j/Logger.error(Ljava/lang/String;Ljava/lang/Object;)V");
    nop("org/apache/logging/log4j/Logger.warn(Ljava/lang/String;Ljava/lang/Throwable;)V");
    nop("org/apache/logging/log4j/Logger.info(Ljava/lang/String;Ljava/lang/Object;)V");
    // Guava
    N_("com/google/common/collect/Lists.newArrayList()Ljava/util/ArrayList;", [](V*) { return va(mk("java/util/ArrayList")); });
    N_("com/google/common/collect/Lists.newArrayList([Ljava/lang/Object;)Ljava/util/ArrayList;", [](V*) { return va(mk("java/util/ArrayList")); });
    // LWJGL (teclado/GL — o jogo ja tementrada propria)
    N_("org/lwjgl/input/Keyboard.isKeyDown(I)Z", [](V*) { return vi(0); });
    nop("org/lwjgl/opengl/GL11.glColor4f(FFFF)V");
    nop("org/lwjgl/opengl/GL11.glBindTexture(II)V");
    // ASM (transformadores de bytecode: sem efeito no AOT)
    nop("org/objectweb/asm/tree/InsnList.add(Lorg/objectweb/asm/tree/AbstractInsnNode;)V");
    N_("org/objectweb/asm/tree/AbstractInsnNode.getOpcode()I", [](V*) { return vi(-1); });
    N_("org/objectweb/asm/tree/InsnNode.<init>(I)V", [](V*) { return V(); });
    N_("org/objectweb/asm/Type.getSort()I", [](V*) { return vi(0); });
    N_("org/objectweb/asm/Type.getType(Ljava/lang/String;)Lorg/objectweb/asm/Type;", [](V*) { return va(mk("org/objectweb/asm/Type")); });
    nop("org/spongepowered/asm/mixin/injection/callback/CallbackInfo.cancel()V");
}
