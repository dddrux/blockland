#!/usr/bin/env bash
# Android 64 bits (arm64-v8a) ou 32 bits (armeabi-v7a) -> executaveis/Blockland-android-64bits.apk | Blockland-android-32bits.apk
# Uso: build/android.sh 64|32 [release]      (BL_ANDROID=release tambem; padrao = APK debug, instalavel direto)
# Requer: JDK 17, Android SDK (ANDROID_HOME) com NDK 26 + CMake 3.22 (o script tenta instalar via sdkmanager), git e rede na 1a vez.
# OpenGL: por padrao gl4es para habilitar shaders/sombras. GLES nativo: BL_ANDROID_GL4ES=0.
# As alteracoes de manifesto/recursos do projeto ficam em data/android/ (aplicadas por data/android/apply.py); a pasta android/ e so o projeto gerado.
set -euo pipefail
source "$(dirname "$0")/lib.sh"
B="${1:-64}"; MODE="${BL_ANDROID:-debug}"; [ "${2:-}" = release ] && MODE=release
case "$B" in 64) ABI=arm64-v8a;; 32) ABI=armeabi-v7a;; *) die "uso: android.sh 64|32 [release]";; esac
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}"; unset ANDROID_SDK_ROOT   # evita conflito do Gradle (ANDROID_HOME != ANDROID_SDK_ROOT); padrao = ~/Android/Sdk (como em tools/port_all.sh)
[ -n "$SDK" ] && [ -d "$SDK" ] || die "defina ANDROID_HOME apontando para o Android SDK"
export ANDROID_HOME="$SDK"
# AGP 8.5 / Gradle 8.7 exigem Java 17 (Java 21+ quebra com "Unsupported class file major version").
# Se o java padrao (ou o JAVA_HOME atual) for mais novo, usa um JDK 17 instalado.
JV="$({ [ -n "${JAVA_HOME:-}" ] && "$JAVA_HOME/bin/java" -version 2>&1 || java -version 2>&1; } | head -1)"
case "$JV" in
  *'"1.8.'*|*'"9.'*|*'"10.'*|*'"11.'*|*'"12.'*|*'"13.'*|*'"14.'*|*'"15.'*|*'"16.'*|*'"17.'*) ;;
  *) for J in /usr/lib/jvm/java-17-openjdk-* /opt/java/openjdk-17 /Library/Java/JavaVirtualMachines/jdk-17*/Contents/Home; do
       [ -x "$J/bin/java" ] && { export JAVA_HOME="$J"; break; }
     done ;;
esac
SM="$SDK/cmdline-tools/latest/bin/sdkmanager"
[ -x "$SM" ] && yes | "$SM" --install "ndk;26.1.10909125" "cmake;3.22.1" "platforms;android-34" "build-tools;34.0.0" >/dev/null || true
[ -x build/android/setup.sh ] || [ -f build/android/setup.sh ] || die "build/android/setup.sh nao existe (a pasta build/android/ do projeto Gradle e necessaria so para buildar o APK)"
[ -f build/android/app/build.gradle ] || die "build/android/app/build.gradle ausente (projeto Gradle incompleto)"
build/android/setup.sh
python3 data/android/apply.py    # manifesto/recursos vindos de data/android (nao de android/)
# assets do jogo -> APK (+ manifesto para extrair no 1o uso; carimbo = hash do CONTEUDO dos assets)
A=build/android/app/src/main/assets; rm -rf "$A"; mkdir -p "$A"; cp -r assets "$A/assets"
# patchMod.19: Mod List do Android precisa dos mod.txt (o resto do mods/ e codigo de conversao, nao vai no APK)
if [ -d mods ]; then mkdir -p "$A/mods"; for f in mods/*/mod.txt; do [ -f "$f" ] || continue; mkdir -p "$A/mods/$(basename "$(dirname "$f")")"; cp "$f" "$A/mods/$(basename "$(dirname "$f")")/"; done; fi
STAMP="$(find assets -type f -exec md5sum {} + | sort -k2 | md5sum | cut -c1-12)"
{ echo "$STAMP"; (cd "$A" && find assets -type f | sort); } > "$A/bl_manifest.txt"
python3 build/android/make-icons.py 2>/dev/null || echo "aviso: sem Pillow, usando icones ja gerados (pip install pillow para atualizar)"
cd build/android
if [ -x ./gradlew ] && [ -s gradle/wrapper/gradle-wrapper.jar ]; then GRADLE=(./gradlew)
elif command -v gradle >/dev/null; then GRADLE=(gradle)
else die "wrapper do Gradle ausente: instale o gradle ou restaure build/android/gradle/wrapper/"; fi
T=$([ "$MODE" = release ] && echo assembleRelease || echo assembleDebug)
GL4ES=true
case "${BL_ANDROID_GL4ES:-1}" in
  0|false|FALSE) GL4ES=false ;;
  1|true|TRUE) ;;
  *) die "BL_ANDROID_GL4ES aceita 0/1 (ou false/true)" ;;
esac
"${GRADLE[@]}" "$T" -PblAbis="$ABI" -PblAndroidGl4es="$GL4ES"
APK="$(ls -t app/build/outputs/apk/$MODE/*.apk | head -1)"; LIST="$(unzip -l "$APK" || true)"; MISS=0; NEED="libc++_shared.so libSDL2.so libGL.so libmain.so"   # BlocklandActivity carrega sempre essa ordem (GL e o tradutor, mesmo no GLES nativo)
for L in $NEED; do case "$LIST" in *"/$L"*) ;; *) echo "FALTA no APK: $L"; MISS=1;; esac; done
[ $MISS = 0 ] || { echo "$LIST" | grep "lib/" || echo "(nenhuma lib)"; die "biblioteca fora do APK (veja a lista acima)"; }
cd "$ROOT"; cp -f "build/android/$APK" "$OUT/Blockland-android-${B}bits.apk"; echo "OK -> executaveis/Blockland-android-${B}bits.apk   (adb install -r)"
