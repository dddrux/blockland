# Blockland no Android

`build/android.sh 64|32 [release]` (da raiz, com `ANDROID_HOME` apontando para o SDK) gera `executaveis/Blockland-android-64bits.apk` ou `...-32bits.apk`.
Requisitos: JDK 17 (o script usa o JDK 17 do sistema se o `java` padrao for mais novo), Android SDK com NDK 26.1 + CMake 3.22 + platform/build-tools 34, git e rede na 1a vez.
O projeto Gradle em `build/android/` (inclusive `app/build.gradle`, `gradle.properties` e `gradle/wrapper/`) faz parte do repositorio; `setup.sh` so copia as classes Java da SDL2 e clona as dependencias (SDL2/gl4es).
As alteracoes do projeto (manifesto/permissoes/icones) ficam em `data/android/` e sao aplicadas por `data/android/apply.py`.

- **OpenGL**: por padrao usa gl4es (`libGL.so`) para disponibilizar os shaders/sombras internos. Para priorizar o GLES nativo, compile com `BL_ANDROID_GL4ES=0`.
- **Vulkan**: `libmain_vk.so` e compilada quando o `glslc` do NDK esta disponivel; o jogo escolhe o renderizador em `options.cfg`. Para sombras por shader, use OpenGL (Vulkan ainda nao implementa esse caminho).
- **Controles**: HUD touch (setas, pular, agachar, camera, chat, pausa, inventario) ligado automaticamente; botao Voltar = Esc; teclado virtual so no chat.
- **Dados**: assets sao extraidos do APK para `Android/data/com.blockland.game/files/` (mundos em `saves/`, logs em `logs/`). Render distance padrao 6.
- Instalacao: `adb install -r executaveis/Blockland-android-64bits.apk`.
