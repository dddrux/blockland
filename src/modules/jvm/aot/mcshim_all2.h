// patchJVM.17: segunda passada dos lotes - bibliotecas comuns (ASM, Gson, Guava, LWJGL, Netty).
inline void initMcAll2() {
    // ASM: nos NAO reescrevemos bytecode (o AOT ja e C++); construtores/arvore sao neutros
    for (auto s : {"org/objectweb/asm/tree/VarInsnNode.<init>(II)V",
                   "org/objectweb/asm/tree/MethodInsnNode.<init>(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V",
                   "org/objectweb/asm/tree/TypeInsnNode.<init>(ILjava/lang/String;)V",
                   "org/objectweb/asm/tree/InsnList.<init>()V",
                   "org/objectweb/asm/tree/InsnList.insertBefore(Lorg/objectweb/asm/tree/AbstractInsnNode;Lorg/objectweb/asm/tree/InsnList;)V",
                   "org/objectweb/asm/tree/ClassNode.accept(Lorg/objectweb/asm/ClassVisitor;)V",
                   "org/objectweb/asm/ClassReader.accept(Lorg/objectweb/asm/ClassVisitor;I)V",
                   "org/lwjgl/opengl/GL11.glEnable(I)V", "org/lwjgl/opengl/GL11.glDisable(I)V",
                   "org/lwjgl/opengl/GL11.glPushMatrix()V", "org/lwjgl/opengl/GL11.glPopMatrix()V",
                   "org/lwjgl/input/Keyboard.enableRepeatEvents(Z)V"}) nop(s);
    N_("org/objectweb/asm/tree/InsnList.get(I)Lorg/objectweb/asm/tree/AbstractInsnNode;", [](V*) { return va(mk("org/objectweb/asm/tree/AbstractInsnNode")); });
    N_("org/objectweb/asm/tree/InsnList.size()I", [](V*) { return vi(0); });
    N_("org/objectweb/asm/tree/InsnList.iterator()Ljava/util/ListIterator;", [](V*) { return va(mk("java/util/ListIterator")); });
    N_("org/objectweb/asm/Type.getDescriptor()Ljava/lang/String;", [](V*) { return va(str("")); });
    N_("org/objectweb/asm/Type.getInternalName()Ljava/lang/String;", [](V*) { return va(str("")); });
    N_("org/objectweb/asm/Type.getArgumentTypes(Ljava/lang/String;)[Lorg/objectweb/asm/Type;", [](V*) { return va(mk("java/lang/Object")); });
    N_("org/objectweb/asm/Type.getOpcode(I)I", [](V*) { return vi(0); });
    N_("org/objectweb/asm/ClassWriter.toByteArray()[B", [](V*) { return va(mk("java/lang/Object")); });
    // Gson
    nop("com/google/gson/GsonBuilder.<init>()V");
    N_("com/google/gson/GsonBuilder.create()Lcom/google/gson/Gson;", [](V*) { return va(mk("com/google/gson/Gson")); });
    N_("com/google/gson/JsonElement.getAsJsonObject()Lcom/google/gson/JsonObject;", [](V*) { return va(mk("com/google/gson/JsonObject")); });
    nop("com/google/gson/JsonObject.<init>()V");
    // Guava
    N_("com/google/common/collect/Maps.newHashMap()Ljava/util/HashMap;", [](V*) { return va(mk("java/util/HashMap")); });
    N_("com/google/common/collect/ImmutableList.builder()Lcom/google/common/collect/ImmutableList$Builder;", [](V*) { return va(mk("com/google/common/collect/ImmutableList$Builder")); });
    N_("com/google/common/collect/ImmutableList$Builder.add(Ljava/lang/Object;)Lcom/google/common/collect/ImmutableList$Builder;", [](V* a) { return a[0]; });
    N_("com/google/common/collect/ImmutableList$Builder.build()Lcom/google/common/collect/ImmutableList;", [](V*) { return va(mk("com/google/common/collect/ImmutableList")); });
    N_("com/google/common/collect/BiMap.get(Ljava/lang/Object;)Ljava/lang/Object;", [](V*) { return V(); });
    N_("com/google/common/collect/Multimap.put(Ljava/lang/Object;Ljava/lang/Object;)Z", [](V*) { return vi(1); });
    N_("com/google/common/base/Strings.isNullOrEmpty(Ljava/lang/String;)Z", [](V* a) { return vi(!a[1].a || nn(a[1].a)->s.empty()); });
    N_("org/apache/commons/lang3/tuple/Pair.of(Ljava/lang/Object;Ljava/lang/Object;)Lorg/apache/commons/lang3/tuple/Pair;", [](V* a) { Obj* p = mk("org/apache/commons/lang3/tuple/Pair"); p->f["left"] = a[1]; p->f["right"] = a[2]; return va(p); });
    // Log4j / authlib / Netty
    nop("org/apache/logging/log4j/Logger.error(Ljava/lang/String;Ljava/lang/Object;Ljava/lang/Object;)V");
    N_("com/mojang/authlib/GameProfile.getId()Ljava/util/UUID;", [](V*) { return V(); });
    N_("io/netty/buffer/ByteBuf.writeByte(I)Lio/netty/buffer/ByteBuf;", [](V* a) { return a[0]; });
}
