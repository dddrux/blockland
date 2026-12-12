// patchJVM.14: terceira leva de ganchos (relatorio final dos 116 mods convertidos).
inline void initMc9() {
    nop("net/minecraftforge/fml/common/eventhandler/EventBus.register(Ljava/lang/Object;)V");
    nop("net/minecraftforge/registries/IForgeRegistry.register(Lnet/minecraftforge/registries/IForgeRegistryEntry;)V");
    N_("net/minecraftforge/fml/common/FMLCommonHandler.instance()Lnet/minecraftforge/fml/common/FMLCommonHandler;", [](V*) { static Obj* h = mk("net/minecraftforge/fml/common/FMLCommonHandler"); return va(h); });
    N_("net/minecraft/client/Minecraft.func_71410_x()Lnet/minecraft/client/Minecraft;", [](V*) { static Obj* mc = mk("net/minecraft/client/Minecraft"); return va(mc); });
    N_("java/lang/Integer.parseInt(Ljava/lang/String;)I", [](V* a) { return vi(atoi(nn(a[1].a)->s.c_str())); });
    N_("java/io/File.<init>(Ljava/io/File;Ljava/lang/String;)V", [](V* a) { if (a[0].a) a[0].a->f["path"] = a[2]; return V(); });
    N_("java/io/File.<init>(Ljava/lang/String;)V", [](V* a) { if (a[0].a) a[0].a->f["path"] = a[1]; return V(); });
    N_("java/io/File.exists()Z", [](V*) { return vi(0); });
    nop("net/minecraft/client/renderer/GlStateManager.func_179131_c(FFFF)V");
    nop("net/minecraft/client/renderer/GlStateManager.func_179114_b(FFFF)V");
    N_("java/lang/IllegalStateException.<init>(Ljava/lang/String;)V", [](V* a) { if (a[0].a) a[0].a->f["msg"] = a[1]; return V(); });
    N_("java/lang/IllegalArgumentException.<init>(Ljava/lang/String;)V", [](V* a) { if (a[0].a) a[0].a->f["msg"] = a[1]; return V(); });
    N_("net/minecraftforge/fml/common/network/NetworkRegistry.newSimpleChannel(Ljava/lang/String;)Lnet/minecraftforge/fml/common/network/simpleimpl/SimpleNetworkWrapper;", [](V*) { return va(mk("net/minecraftforge/fml/common/network/simpleimpl/SimpleNetworkWrapper")); });
    N_("net/minecraft/world/WorldProvider.getDimension()I", [](V*) { return vi(0); });
    N_("net/minecraft/item/Item.<init>()V", [](V*) { return V(); });
    N_("java/lang/Class.isAssignableFrom(Ljava/lang/Class;)Z", [](V* a) { return vi(a[0].a == a[1].a); });
    N_("net/minecraft/item/ItemStack.func_77952_i()I", [](V* a) { return vi(a[0].a->f["meta"].i); });
    N_("java/util/LinkedList.<init>()V", [](V*) { return V(); });
    N_("java/lang/System.currentTimeMillis()J", [](V*) { return vj((int64_t)std::time(nullptr) * 1000); });
    N_("java/util/List.remove(Ljava/lang/Object;)Z", [](V*) { return vi(0); });
    N_("java/lang/reflect/Method.invoke(Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;", [](V*) { return V(); });
    N_("java/lang/reflect/Field.get(Ljava/lang/Object;)Ljava/lang/Object;", [](V*) { return V(); });
    N_("java/lang/reflect/Constructor.newInstance([Ljava/lang/Object;)Ljava/lang/Object;", [](V*) { return V(); });
    N_("java/lang/Class.forName(Ljava/lang/String;)Ljava/lang/Class;", [](V* a) { Obj* c = mk("java/lang/Class"); c->f["name"] = a[1]; return va(c); });
    N_("net/minecraft/client/gui/FontRenderer.func_78276_b(Ljava/lang/String;III)I", [](V* a) { return vi(nn(a[1].a)->s.size() * 6); });
    N_("net/minecraftforge/common/config/Configuration.<init>(Ljava/io/File;)V", [](V*) { return V(); });
    nop("net/minecraftforge/common/config/Configuration.save()V");
    N_("net/minecraftforge/fml/common/Loader.isModLoaded(Ljava/lang/String;)Z", [](V*) { return vi(0); });
    N_("net/minecraft/client/resources/I18n.func_135052_a(Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String;", [](V* a) { return a[1]; });
    N_("net/minecraftforge/fml/common/event/FMLPreInitializationEvent.getSuggestedConfigurationFile()Ljava/io/File;", [](V*) { Obj* f = mk("java/io/File"); f->f["path"].a = str("mod.cfg"); return va(f); });
    N_("net/minecraft/client/gui/GuiButton.<init>(IIIIILjava/lang/String;)V", [](V*) { return V(); });
    N_("net/minecraft/nbt/NBTTagList.<init>()V", [](V*) { return V(); });
    nop("net/minecraft/nbt/NBTTagList.func_74742_a(Lnet/minecraft/nbt/NBTBase;)V");
    nop("net/minecraftforge/common/config/Configuration.hasChanged()Z");
}
