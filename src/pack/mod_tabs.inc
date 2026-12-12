// GERADO por tools/mod_assets.py. NAO editar a mao.
// Cada mod com texturas ganha uma aba; blocos genericos sao colocaveis.
static void registerModTabs() {
  struct MT { const char* pre; const char* name; };
  static const MT MTAB[] = {
    {"3dskinlayers_forge_mc1_1_", "3dSkinLayers-forge-mc1.12.2-1.2.0"},
    {"_1_12_1_12_2_torchbowmod_", "[1.12-1.12.2]TorchBowMod_v1.4"},
    {"___crashassistant_forge__", "!!!CrashAssistant-forge-1.12.2-1.11.12"},
    {"_mixinbooter_10_7_", "!mixinbooter-10.7"},
    {"_supermartijn642corelib__", "_supermartijn642corelib-1.1.26b-forge-mc1.12"},
    {"accelerator_beta_1_4_1_1_", "Accelerator Beta 1.4.1 1.12.2"},
    {"aiimprovements_1_12_0_0__", "AIImprovements-1.12-0.0.1b3"},
    {"airport__1_12_2__2_4_10_", "AirPort-[1.12.2]-2.4.10"},
    {"ambientsounds_v3_1_7_mc1_", "AmbientSounds_v3.1.7_mc1.12.2"},
    {"appleskin_mc1_12_1_0_14_", "AppleSkin-mc1.12-1.0.14"},
    {"armoreablemobs_1_12_2_1__", "armoreablemobs-1.12.2-1.1.8"},
    {"attributefix_forge_1_12__", "AttributeFix-Forge-1.12.2-1.0.12"},
    {"autoreconnect_1_1_", "autoreconnect-1.1"},
    {"backpacked_1_4_3_1_12_2_", "backpacked-1.4.3-1.12.2"},
    {"betteradvancements_1_12__", "BetterAdvancements-1.12.2-0.1.0.77"},
    {"betterbuilderswands_1_12_", "BetterBuildersWands-1.12.2-0.13.2.271+5997513"},
    {"biomesoplenty_1_12_2_7_0_", "BiomesOPlenty-1.12.2-7.0.1.2445-universal"},
    {"bookshelf_1_12_2_2_3_590_", "Bookshelf-1.12.2-2.3.590"},
    {"bottledair_1_12_2_1_0_", "bottledair_1.12.2-1.0"},
    {"carryon_1_12_2_1_12_7_23_", "carryon-1.12.2-1.12.7.23"},
    {"chisel_mc1_12_2_1_0_2_45_", "Chisel-MC1.12.2-1.0.2.45"},
    {"cjcm_1_0_", "cjcm-1.0"},
    {"clumps_3_1_2_", "Clumps-3.1.2"},
    {"collective_1_12_2_3_0_", "collective-1.12.2-3.0"},
    {"comforts_1_12_2_1_4_1_3_", "comforts-1.12.2-1.4.1.3"},
    {"connectedglass_1_1_14_fo_", "connectedglass-1.1.14-forge-mc1.12"},
    {"controllable_0_11_2_1_12_", "controllable-0.11.2-1.12.2"},
    {"controlling_3_0_12_4_", "Controlling-3.0.12.4"},
    {"coroutil_1_12_1_1_2_37_", "coroutil-1.12.1-1.2.37"},
    {"corpse_1_12_2_1_0_8_", "corpse-1.12.2-1.0.8"},
    {"cosmeticarmorreworked_1__", "CosmeticArmorReworked-1.12.2-v5a"},
    {"crafttweaker2_1_12_4_1_2_", "CraftTweaker2-1.12-4.1.20.718"},
    {"creativecore_v1_10_71_mc_", "CreativeCore_v1.10.71_mc1.12.2"},
    {"ctm_mc1_12_2_1_0_2_31_", "CTM-MC1.12.2-1.0.2.31"},
    {"doubledoors_1_12_2_2_5_", "doubledoors_1.12.2-2.5"},
    {"dynamictrees_1_12_2_0_9__", "DynamicTrees-1.12.2-0.9.29"},
    {"dynamictreesic2_1_12_2_1_", "DynamicTreesIC2-1.12.2-1.2.3"},
    {"entityculling_1_12_2_1_6_", "entityculling-1.12.2-1.6.3"},
    {"fastasyncworldedit_forge_", "FastAsyncWorldEdit-forge112-25.10.06-fb8a81c-1289-22.4.3"},
    {"fastbuilder_1_12_2_", "fastbuilder_1_12_2"},
    {"fasterladderclimbing_1_1_", "FasterLadderClimbing-1.12-0.1-146"},
    {"fastflyblockbreaking_mc1_", "fastflyblockbreaking-MC1.9.4-MC1.12.2-1.1"},
    {"fastfurnace_1_12_2_1_3_1_", "FastFurnace-1.12.2-1.3.1"},
    {"fastleafdecay_v14_", "FastLeafDecay-v14"},
    {"fastquit_3_0_2_1_12_2for_", "fastquit-3.0.2+1.12.2forge"},
    {"fastworkbench_1_12_2_1_7_", "FastWorkbench-1.12.2-1.7.4"},
    {"fpscoord_1_0_", "FpsCoord-1.0"},
    {"furniture_6_3_2_1_12_2_", "furniture-6.3.2-1.12.2"},
    {"fusion_1_3_16_forge_mc1__", "fusion-1.3.16-forge-mc1.12"},
    {"galacticraft_1_12_2_4_0__", "Galacticraft-1.12.2-4.0.7"},
    {"geckolib_forge_1_12_2_3__", "geckolib-forge-1.12.2-3.0.31"},
    {"guns_0_15_3_1_12_2_", "guns-0.15.3-1.12.2"},
    {"helicopter_1_0_0_1_12_2_", "Helicopter-1.0.0-1.12.2"},
    {"icfluxnetworkenergylimit_", "icfluxnetworkenergylimitfix-1.0.0"},
    {"improving_minecraft_1_12_", "Improving Minecraft-1.12.2"},
    {"industrialcraft_2_2_8_22_", "industrialcraft-2-2.8.222-ex112"},
    {"ironbackpacks_1_12_2_3_0_", "IronBackpacks-1.12.2-3.0.8-12"},
    {"ironchest_1_12_2_7_0_72__", "ironchest-1.12.2-7.0.72.847"},
    {"ironfurnaces_1_3_5_", "ironfurnaces-1.3.5"},
    {"jade_0_1_0_", "Jade-0.1.0"},
    {"jei_1_12_2_4_24_0_1042_", "jei_1.12.2-4.24.0.1042"},
    {"kubejs_forge_1_12_2_1_1__", "KubeJS-forge-1.12.2-1.1.0.65"},
    {"legendofherobrine_1_12_2_", "LegendOfHerobrine-1.12.2-0.5.4"},
    {"lootr_1_12_2_0_6_2_", "lootr-1.12.2-0.6.2"},
    {"lucky_block_forge_1_12_2_", "lucky-block-forge-1.12.2-2.0"},
    {"mcjtylib_1_12_3_5_4_", "mcjtylib-1.12-3.5.4"},
    {"mcw_bridges_1_0_6b_mc1_1_", "mcw-bridges-1.0.6b-mc1.12.2"},
    {"mcw_doors_1_0_3_mc1_12_2_", "mcw-doors-1.0.3-mc1.12.2"},
    {"mcw_fences_1_0_0_mc1_12__", "mcw-fences-1.0.0-mc1.12.2"},
    {"mcw_furniture_1_0_1_mc1__", "mcw-furniture-1.0.1-mc1.12.2beta"},
    {"mcw_lights_1_0_6_mc1_12__", "mcw-lights-1.0.6-mc1.12.2forge"},
    {"mcw_paths_1_0_2forge_mc1_", "mcw-paths-1.0.2forge-mc1.12.2"},
    {"mcw_roofs_1_0_2_mc1_12_2_", "mcw-roofs-1.0.2-mc1.12.2"},
    {"mcw_trapdoors_1_0_4_mc1__", "mcw-trapdoors-1.0.4-mc1.12.2"},
    {"mcw_windows_1_0_0_mc1_12_", "mcw-windows-1.0.0-mc1.12.2"},
    {"mcwfuncfurn_1_2_1_", "mcwfuncfurn-1.2.1"},
    {"minecraftcapes_forge_1_1_", "MinecraftCapes Forge 1.12.2-1.1.0"},
    {"moreplayermodels_1_12_2__", "MorePlayerModels_1.12.2-(05Dec19)"},
    {"mousetweaks_2_10_1_mc1_1_", "MouseTweaks-2.10.1-mc1.12.2"},
    {"naturescompass_1_12_2_1__", "NaturesCompass-1.12.2-1.8.5"},
    {"neonium_1_1_3_", "neonium-1.1.3"},
    {"netherending_ores_1_12_2_", "Netherending-Ores-1.12.2-1.4.2"},
    {"newwalls_1_12_2_1_0_0_", "NewWalls-1.12.2-1.0.0"},
    {"notenoughwands_1_12_1_8__", "notenoughwands-1.12-1.8.1"},
    {"obfuscate_0_4_2_1_12_2_", "obfuscate-0.4.2-1.12.2"},
    {"opencomputers_mc1_12_2_1_", "OpenComputers-MC1.12.2-1.8.10+258943363"},
    {"opencomputersicbmaddon_1_", "OpenComputersICBMAddon-1.3"},
    {"openglasses_mc1_12_2_1_5_", "OpenGlasses-MC1.12.2-1.5.5"},
    {"packagedauto_1_12_2_1_0__", "PackagedAuto-1.12.2-1.0.24.74"},
    {"packetfixer_forge_2_1_0__", "PacketFixer-forge-2.1.0-1.12.2"},
    {"phosphorcrashfix_1_12_2__", "PhosphorCrashFix-1.12.2-1.0.0"},
    {"pigfolk_villages_1_12_2__", "pigfolk-villages-1.12.2-forge-1.9.4"},
    {"pigstep_1_12_", "pigstep-1.12"},
    {"placebo_1_12_2_1_6_1_", "Placebo-1.12.2-1.6.1"},
    {"re_zombies_v1_5_ver_1_12_", "Re-Zombies-V1.5-Ver-1.12.2"},
    {"realistictorches_1_12_2__", "RealisticTorches-1.12.2-2.1.2"},
    {"reverseconnect_1_1_1_12__", "ReverseConnect-1.1-1.12.2-forge"},
    {"roughlyenoughids_2_3_1_", "RoughlyEnoughIDs-2.3.1"},
    {"similsaxtranstructors_1__", "SimilsaxTranstructors-1.12-1.0.22"},
    {"sixteendimensions_1_12_2_", "SixteenDimensions 1.12.2 1.2.5 FinalAlkoWorld"},
    {"sleep_vote_forge_1_12_2__", "sleep-vote-forge-1.12.2-0.1.0"},
    {"spark_forge_", "spark-forge"},
    {"sunglasses_and_more_1_1_", "Sunglasses and more 1.1"},
    {"supermartijn642configlib_", "supermartijn642configlib-1.1.8-forge-mc1.12"},
    {"terrafirmacraft_mc1_12_2_", "TerraFirmaCraft-MC1.12.2-1.7.23.181"},
    {"thutcore_1_12_2_5_21_0_", "thutcore-1.12.2-5.21.0"},
    {"thuttech_1_12_2_6_1_6_", "thuttech-1.12.2-6.1.6"},
    {"trashslot_1_12_2_8_4_10_", "TrashSlot_1.12.2-8.4.10"},
    {"vehicle_mod_0_44_1_1_12__", "vehicle-mod-0.44.1-1.12.2"},
    {"voicechat_forge_1_12_2_2_", "voicechat-forge-1.12.2-2.6.27"},
    {"waystones_1_12_2_4_1_0_", "Waystones_1.12.2-4.1.0"},
    {"worldedit_forge_mc1_12_2_", "worldedit-forge-mc1.12.2-6.1.10-dist"},
    {"worldedit_wanditems_v1_1_", "worldedit-wanditems-v1.1-mc1.12.2"},
    {"xaerolib_forge_1_12_2_1__", "xaerolib-forge-1.12.2-1.7.3"},
    {"xaerominimap_forge_1_12__", "xaerominimap-forge-1.12.2-26.6.0"},
    {"xaeroworldmap_forge_1_12_", "xaeroworldmap-forge-1.12.2-1.47.0"},
  };
  { ModDef all; all.name = "Mods 1.12.2";
    for (int i = 0; i < (int)PK.size(); i++) {
      const std::string& f = PK[i].file;
      const size_t sl = f.find('/'); if (sl == std::string::npos) continue;
      bool mod = false;
      for (const MT& mt : MTAB) if (f.compare(sl + 1, strlen(mt.pre), mt.pre) == 0) { mod = true; break; }
      if (!mod) continue;
      if (f.find("helmet") != std::string::npos || f.find("chestplate") != std::string::npos || f.find("leggings") != std::string::npos || f.find("boots") != std::string::npos) PK[i].stack = 1;
      all.ids.push_back(PK0 + i);
    }
    if (!all.ids.empty()) { TABS.push_back({"Mods 1.12.2", all.ids[0], false, false, -1}); MODS.push_back(all); }
  }
  for (const MT& mt : MTAB) {
    ModDef d; d.name = mt.name; int icon = 0;
    for (int i = 0; i < (int)PK.size(); i++) {
      const std::string& f = PK[i].file;
      const size_t sl = f.find('/'); if (sl == std::string::npos) continue;
      if (f.compare(sl + 1, strlen(mt.pre), mt.pre) != 0) continue;
      if (f.compare(0, 6, "block/") == 0) { PK[i].cube = true; PK[i].ft[0] = PK[i].ft[1] = PK[i].ft[2] = PK[i].tile; }
      if (!icon) icon = PK0 + i;
      d.ids.push_back(PK0 + i);
    }
    if (d.ids.empty()) continue;
    TABS.push_back({mt.name, icon, false, false, -1});
    MODS.push_back(d);
  }
  logInfo("ModTabs: %d abas de mods", (int)TABS.size() - 13);
}
static int modArmorSlot(int id) {
  if (!isPk(id)) return -1;
  const std::string& f = PK[id - PK0].file;
  if (f.find("helmet") != std::string::npos) return 0;
  if (f.find("chestplate") != std::string::npos) return 1;
  if (f.find("leggings") != std::string::npos) return 2;
  if (f.find("boots") != std::string::npos) return 3;
  return -1;
}
static int modArmorPts(int id) { const int s = modArmorSlot(id); return s < 0 ? 0 : (s == 1 ? 8 : s == 2 ? 6 : 3); }
