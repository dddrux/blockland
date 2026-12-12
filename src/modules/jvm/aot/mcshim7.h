// patchJVM.12: ganchos acrestados pelo levantamento automático (tools/mod_hooks.sh).
// Cada entrada aqui tira uma chamada "faltando" dos mods convertidos; comportamento minimo, sem trazer o Forge inteiro.
inline void initMc7() {
    // EventBus / configuracao (a maioria dos mods so registra e salva; o Cfg real ja vive em api::Cfg)
    nop("net/minecraftforge/fml/common/eventhandler/EventBus.register(Ljava/lang/Object;)V");
    nop("net/minecraftforge/common/config/Configuration.save()V");
    nop("net/minecraftforge/common/config/Configuration.hasChanged()Z");
    N_("net/minecraftforge/common/config/Configuration.<init>(Ljava/io/File;)V", [](V*) { return V(); });
    N_("net/minecraftforge/common/config/Configuration.getBoolean(Ljava/lang/String;Ljava/lang/String;ZLjava/lang/String;)Z", [](V* a) { return vi(a[3].i != 0); });
    N_("net/minecraftforge/common/config/Configuration.get(Ljava/lang/String;Ljava/lang/String;ZLjava/lang/String;)Lnet/minecraftforge/common/config/Property;", [](V* a) { Obj* p = mk("net/minecraftforge/common/config/Property"); p->f["bool"].i = a[3].i; return va(p); });
    N_("net/minecraftforge/common/config/Property.getBoolean(Z)Z", [](V* a) { return vi(a[0].a->f["bool"].i); });
    N_("net/minecraftforge/common/config/Configuration.toString()Ljava/lang/String;", [](V*) { return va(str("")); });
    N_("net/minecraftforge/fml/client/config/GuiConfig.getAbridgedConfigPath(Ljava/lang/String;)Ljava/lang/String;", [](V* a) { return a[1]; });
    N_("net/minecraftforge/common/config/Configuration.getCategory(Ljava/lang/String;)Lnet/minecraftforge/common/config/ConfigCategory;", [](V*) { return va(mk("net/minecraftforge/common/config/ConfigCategory")); });
    N_("net/minecraftforge/fml/common/Loader.isModLoaded(Ljava/lang/String;)Z", [](V*) { return vi(0); });
    N_("net/minecraftforge/fml/common/event/FMLPreInitializationEvent.getSuggestedConfigurationFile()Ljava/io/File;", [](V*) { Obj* f = mk("java/io/File"); f->f["path"].a = str("mod.cfg"); return va(f); });
    // Cliente: singleton Minecraft e gerenciador de textura (as chamadas de render ja sao no-op no shim 3)
    N_("net/minecraft/client/Minecraft.func_71410_x()Lnet/minecraft/client/Minecraft;", [](V*) { static Obj* mc = mk("net/minecraft/client/Minecraft"); return va(mc); });
    N_("net/minecraft/client/Minecraft.func_110434_K()Lnet/minecraft/client/renderer/texture/TextureManager;", [](V*) { static Obj* tm = mk("net/minecraft/client/renderer/texture/TextureManager"); return va(tm); });
    nop("net/minecraft/client/renderer/texture/TextureManager.func_110577_a(Lnet/minecraft/util/ResourceLocation;)V");
    nop("net/minecraft/client/renderer/GlStateManager.func_179140_f()V");
    nop("net/minecraft/client/renderer/GlStateManager.func_179101_C()V");
    nop("net/minecraft/client/renderer/GlStateManager.func_179152_a(FFF)V");
    nop("net/minecraft/client/renderer/RenderHelper.func_74518_a()V");
    nop("net/minecraft/client/renderer/RenderHelper.func_74520_c()V");
    N_("net/minecraft/client/Minecraft.func_152344_a(Ljava/lang/Runnable;)Lcom/google/common/util/concurrent/ListenableFuture;", [](V*) { return va(mk("com/google/common/util/concurrent/ListenableFuture")); });
    // I18n: devolve a propria chave (o texto pt-br ja vem de mods/ptbr.inc no jogo)
    N_("net/minecraft/client/resources/I18n.func_135052_a(Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String;", [](V* a) { return a[1]; });
    // Rede Forge: sem servidor dedicado no Blockland, so registra e descarta
    nop("net/minecraftforge/fml/common/network/simpleimpl/SimpleNetworkWrapper.registerMessage(Ljava/lang/Class;Ljava/lang/Class;ILnet/minecraftforge/fml/relauncher/Side;)V");
    nop("net/minecraftforge/fml/common/network/simpleimpl/SimpleNetworkWrapper.sendToServer(Lnet/minecraftforge/fml/common/network/simpleimpl/IMessage;)V");
    nop("net/minecraftforge/fml/common/network/simpleimpl/SimpleNetworkWrapper.sendTo(Lnet/minecraftforge/fml/common/network/simpleimpl/IMessage;Lnet/minecraft/entity/player/EntityPlayerMP;)V");
    N_("net/minecraftforge/fml/common/network/simpleimpl/MessageContext.getServerHandler()Lnet/minecraft/network/NetHandlerPlayServer;", [](V*) { return va(mk("net/minecraft/network/NetHandlerPlayServer")); });
    // Excecoes usadas como controle de fluxo pelos mods
    N_("java/lang/IllegalArgumentException.<init>(Ljava/lang/String;)V", [](V* a) { if (a[0].a) a[0].a->f["msg"] = a[1]; return V(); });
}
