# Twine — arbre de sources figé

Le DSP Plaits/Palette est **déjà patché** (3 patchs appliqués) et réduit aux fichiers réellement utilisés ; les banques `.syx` et le registre de moteurs sont **déjà générés**. Aucune étape de préparation, ni `patch`, ni Python au moment de compiler.

```
twine/
  dsp/plaits/ , dsp/stmlib/   sources du DSP (modifiables directement) ; engine_config.h = registre généré
  src/                        PaletteVoice, ModelSelector, SwitchFader, Twine.cpp (le tien : non fourni ici)
                              + generated_syx_banks.* et twine_engines.* (GENERES)
  mk/                         twine_pre.mk, twine_post.mk (Rack/Make) · twine.cmake (MetaModule)
  tools/                      regenerate.py, générateurs, catalogue, liste de moteurs, syx/ (banques sources)
  tools/patches_deja_appliques/   pour mémoire uniquement
  tests/                      run_all_tests.sh (hôte Linux/g++, C++11)
```
* Include : `-Itwine/dsp -Itwine/src` (les fragments s'en occupent). `-DTEST` obligatoire (pas de code STM32).
* **Changer les banques ou les moteurs** : `python3 twine/tools/regenerate.py [--syx-dir D] [--exclude F]`, puis recompiler.
* **Composer une banque** à partir de sons d'autres banques : `tools/bank_composer/BankComposer.bat` (interface graphique, écoute par le moteur FM de Twine via `dx7render.dll`, recompilable avec `build_dx7render.sh`) ou `tools/compose_bank.py` (ligne de commande, recette texte).
* Les fichiers `src/generated_*` et `src/twine_engines.*` et `dsp/plaits/dsp/engine_config.h` sont écrasés par `regenerate.py` : ne pas les éditer à la main.
* Licences : tout le code repris (Plaits, stmlib, Plaits Palette de Rubato Audio [github.com/lylepmills/eurorack], autres moteurs) est MIT, en-têtes conservés ; 6 petits fichiers Rubato sans en-tête de licence sont couverts par le README de leur dépôt (« STM32F projects: MIT »). Avis de copyright regroupés dans `CREDITS-LICENSES.txt`, livré dans les paquets Rack et MetaModule (Makefile, CMakeLists.txt). Plugin GPL-3.0-or-later.
