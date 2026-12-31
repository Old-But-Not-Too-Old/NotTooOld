#!/usr/bin/env bash
# Construit l'un des deux plugins à partir du même arbre de sources.
#
#   ./build.sh release [cibles...]   plugin NotTooOld     : modules publiés (statut release)
#   ./build.sh dev     [cibles...]   plugin NotTooOld_dev : modules en développement (statut dev)
#
# Cibles (défaut : rack mm) :
#   rack      plugin VCV Rack  -> dist/<slug>-<version>-<arch>.vcvplugin
#   install   rack + installation dans le dossier utilisateur de Rack
#   mm        plugin MetaModule -> dist/<slug>-v<version>.mmplugin
#   sim       simulateur MetaModule de 4ms avec ce plugin intégré (voir MAINTENANCE.md)
#
# La liste des modules et leur statut sont dans modules.json. Le dépôt garde les
# fichiers générés de la variante release : après un build dev, ils sont regénérés
# en release (même en cas d'erreur).
#
# Variables reconnues : RACK_DIR, METAMODULE_SDK_DIR, ARM_TOOLCHAIN, JOBS.
set -euo pipefail
cd "$(dirname "$0")"

VARIANT=${1:-}
case "$VARIANT" in
  release|dev) shift ;;
  *) sed -n '2,17p' "$0"; exit 1 ;;
esac
TARGETS=${*:-rack mm}

RACK_DIR=${RACK_DIR:-C:/DevModulaire/Rack-SDK}
METAMODULE_SDK_DIR=${METAMODULE_SDK_DIR:-C:/DevModulaire/metamodule-plugin-sdk}
ARM_TOOLCHAIN=${ARM_TOOLCHAIN:-/c/DevModulaire/arm-gnu-toolchain-15.3.rel2-mingw-w64-i686-arm-none-eabi/bin}
JOBS=${JOBS:-8}
export PATH="/c/msys64/mingw64/bin:/c/msys64/usr/bin:$ARM_TOOLCHAIN:$PATH"
export PYTHONIOENCODING=utf-8
PY=python3

# Dossier temporaire inscriptible (TMP/TEMP pointent parfois sur C:\WINDOWS).
T=${LOCALAPPDATA:-C:/Users/$USERNAME/AppData/Local}/Temp
export TMP=$T TEMP=$T TMPDIR=$T
LOCALAPPDATA=${LOCALAPPDATA:-C:/Users/$USERNAME/AppData/Local}
MAKE_VARS=(RACK_DIR="$RACK_DIR" TMP="$T" TEMP="$T" TMPDIR="$T" LOCALAPPDATA="$LOCALAPPDATA")

restore() { $PY scripts/modules.py release >/dev/null; }
if [ "$VARIANT" = dev ]; then trap restore EXIT; fi

$PY scripts/modules.py "$VARIANT"
SLUG=$(jq -r .slug plugin.json)
VERSION=$(jq -r .version plugin.json)

mkdir -p dist
for t in $TARGETS; do
  case "$t" in
    rack|install)
      # make dist vide dist/ : on met de côté les .mmplugin déjà construits.
      mkdir -p build
      mv dist/*.mmplugin build/ 2>/dev/null || true
      make "${MAKE_VARS[@]}" -j"$JOBS"
      make "${MAKE_VARS[@]}" dist
      mv build/*.mmplugin dist/ 2>/dev/null || true
      if [ "$t" = install ]; then
        # (pas « make install » : il relance make dist, qui vide dist/)
        P="$LOCALAPPDATA/Rack2/plugins-win-x64"
        mkdir -p "$P" && cp dist/"$SLUG-$VERSION"-*.vcvplugin "$P/"
        echo "installé dans $P"
      fi
      ;;
    mm)
      B=build-mm
      cmake -B $B -G Ninja -DMETAMODULE_SDK_DIR="$METAMODULE_SDK_DIR" \
            -DCMAKE_TOOLCHAIN_FILE="$METAMODULE_SDK_DIR/cmake/arm-none-eabi-gcc.cmake" >/dev/null
      SDK_SCRIPTS="$METAMODULE_SDK_DIR/scripts"
      $PY "$SDK_SCRIPTS/check_plugin_mm_json.py" --plugin-mm-json plugin-mm.json --plugin-json plugin.json
      cmake --build $B
      # Sous Windows, le SDK appelle ses scripts .py directement : sans association
      # de fichiers .py, ils ne s'exécutent pas (sans erreur) et plugin-mm.json
      # manque dans le paquet. On les lance ici et on refait l'archive.
      $PY "$SDK_SCRIPTS/check_syms.py" --plugin "$B/$SLUG.so" --api "$METAMODULE_SDK_DIR/api-symbols.txt" >/dev/null
      $PY "$SDK_SCRIPTS/resolve_element_groups.py" --in plugin-mm.json \
          --out "$B/$SLUG/plugin-mm.json" --elf "$B/$SLUG-debug.so"
      # presets : le SDK ne les recopie qu'à l'édition de liens
      rm -rf "$B/$SLUG/presets" && mkdir -p presets && cp -r presets "$B/$SLUG/presets"
      (cd $B && rm -f "$SLUG.mmplugin" && cmake -E tar cf "$SLUG.mmplugin" "$SLUG")
      cp "$B/$SLUG.mmplugin" "dist/$SLUG-v$VERSION.mmplugin"
      ;;
    sim)
      # Simulateur MetaModule de 4ms (clone de github.com/4ms/metamodule, correctifs
      # scripts/mm_sim/simulator-windows.patch appliqués) avec ce plugin intégré.
      # Captures : scripts/mm_screenshot.py. Voir MAINTENANCE.md.
      SIM=${MM_SIM_DIR:-C:/DevModulaire/metamodule/simulator}
      [ -d "$SIM" ] || { echo "simulateur absent : $SIM (voir MAINTENANCE.md)"; exit 1; }
      OMIT=()
      for b in AudibleInstruments Befaco hetrickcv nonlinearcircuits eightfold Valley RackCore; do
        OMIT+=(-DOMIT_BRAND_$b=ON)
      done
      # reconfiguration seulement si la variante a changé (le plugin intégré porte le slug)
      if ! grep -q "EXT_BUILTIN_BRAND_LIBNAMES:UNINITIALIZED=$SLUG\$" "$SIM/build/CMakeCache.txt" 2>/dev/null; then
        (cd "$SIM" && cmake --fresh --preset Default -DLOG_LEVEL=WARN -DSIMULATOR_MIDI=OFF \
            -DCMAKE_BUILD_TYPE=RelWithDebInfo "${OMIT[@]}" \
            -DEXT_BUILTIN_BRAND_PATHS="$(pwd -W 2>/dev/null || pwd)" -DEXT_BUILTIN_BRAND_LIBNAMES="$SLUG" >/dev/null)
      fi
      SIM_SCRIPTS="$SIM/../firmware/metamodule-plugin-sdk/scripts"
      # même problème des .py sous Windows : plugin-mm.json et l'en-tête de l'image des ressources
      cmake --build "$SIM/build" --target "$SLUG" >/dev/null
      $PY "$SIM_SCRIPTS/resolve_element_groups.py" --in plugin-mm.json \
          --out "$SIM/build/builtins/$SLUG/plugin-mm.json" --elf "$SIM/build/builtins/$SLUG/lib$SLUG.a" --best-effort
      cmake --build "$SIM/build" -j"$JOBS"
      $PY "$SIM/../firmware/flashing/uimg_header.py" --name Assets "$SIM/build/assets.uimg.tar" "$SIM/build/assets.uimg"
      echo "simulateur : $SIM/build/simulator.exe"
      ;;
    *) echo "cible inconnue : $t"; exit 1 ;;
  esac
done
echo
echo "== $SLUG $VERSION ($VARIANT) =="
ls -l dist/ | grep -F "$SLUG" || true
