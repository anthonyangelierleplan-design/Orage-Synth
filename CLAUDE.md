# Orage — notes pour Claude

Synthé 6 voix + rack d'effets (Orage) et rack seul (Orage FX), JUCE 8 / C++17. Tout est décrit dans :
- `README.md` : ce que fait le plugin aujourd'hui ; `CHANGELOG.md` : l'historique, avec les mesures ;
- `KNOWLEDGE.md` : base de connaissances Foudre Audio (pièges, méthodes de modélisation des filtres et de calibrage des presets, checklist avant envoi) — **à lire avant de toucher au moteur** ;
- `tools/tests/LISEZMOI.md` : les tests ; `tools/presets/LISEZMOI.txt` : la génération des presets.

Carte du code : `Source/Synth.h` (voix, VCO, filtres circuit, enveloppes, LFO), `Source/Engine.h` (rack d'effets, patchbay), `Source/Arp.h` (arpégiateur / séquenceur), `Source/PluginProcessor.cpp` (paramètres, MIDI, état sauvé, presets d'usine), `Source/PluginEditor.cpp` (rack, thèmes, potards), `Source/SynthEditor.cpp` (pages SYNTH / ARP / MATRIX). `ORAGE_SYNTH=1` → instrument, `0` → Orage FX.

## Qui, comment
- Le propriétaire est musicien, pas développeur (il se dit novice). Parle-lui **en français**, simplement, sans jargon inutile. Sois franc : si une méthode ou un outil plus efficace existe, propose-le d'emblée.
- Le partage des rôles : lui = les oreilles et les mains (il teste dans Ableton avec son **ASM Hydrasynth Keyboard** et un **Expressive E Osmose**), Claude = le code. Claude ne peut pas écouter : il mesure (niveaux, spectre, clics, repliement) et le laisse trancher à l'oreille.
- Avant un gros chantier ou un choix de design : montre un aperçu (capture, maquette) **avant** de coder ou de lancer un build.

## Règles de la gamme Foudre Audio (à garder d'un plugin à l'autre)
- Fenêtre redimensionnable ; cran magnétique au zéro des potards ; **démarrage neutre** (rien d'agressif à l'ouverture, modules d'effets à zéro quand on les active).
- Potards crantés pour les choix, libellés jamais coupés ; rien ne se chevauche ni n'est masqué.
- Les anciens projets et presets doivent se rouvrir **à l'identique** (toute nouveauté est neutre par défaut ; versionner les formats sauvegardés).
- Presets : niveaux mesurés et calés sur leur catégorie ; seuls les modules réellement utilisés sont activés.
- Les thèmes clairs actuels sont jugés trop peu lisibles : il joue en thème sombre.

## Circuit de travail
1. Une branche par version (`preview/...` ou `vX-nom`), jamais directement sur `main`.
2. Avant d'envoyer : la checklist de `KNOWLEDGE.md` (`bash tools/tests/run.sh` sans échec — aussi lancé automatiquement par GitHub avant le build), README (état actuel) et CHANGELOG (nouvelle version en haut) à jour.
3. Push de la branche → GitHub Actions compile (Windows). Il teste. **Fusion sur `main` seulement après son « go »** : `main` publie la Release `latest` qu'il télécharge.
4. Jamais de fichiers générés dans le dépôt (`build/`, `.raw`, `.wav`, `.o`). Ne pas mettre l'adresse e-mail du propriétaire dans les commits ou les fichiers.

## Compiler sur son PC (Windows)
- Pré-requis : Git, CMake, Visual Studio 2022 Build Tools (C++). JUCE 8.0.4 est téléchargé par CMake.
- `cmake -B build -G "Visual Studio 17 2022"` puis `cmake --build build --config Release`.
- Hors GitHub, le build copie les `.vst3` dans `C:\Program Files\Common Files\VST3` (il faut un terminal lancé en administrateur, sinon copier à la main depuis `build\*_artefacts\Release\VST3`). Il doit relancer Ableton (ou rescanner) pour charger la nouvelle version.

## La famille (dépôts GitHub de anthonyangelierleplan-design)
- **Orage-Synth** : Orage + Orage FX. Le plus brut / expérimental. (Orage-FX-V3 = ancien dépôt.)
- **Zephyr-VST** : Zephyr + Zephyr FX. Bâti sur le moteur d'Orage (v20b puis v22c), identité propre : lumineux, vintage, filtre PROPHET calé sur un Prophet-6.
- **Thunder-VST** : claviers vintage créatifs (orgue à roues, Rhodes, Wurlitzer, Vox, Clavinet), moteur de synthèse (pas de samples).
- Orage et Zephyr ont divergé : une fonction commune se reporte **à la main**, en gardant l'identité de chacun (ex. Orage v23 → Zephyr v4). Projet décidé : un dépôt commun **Foudre-Core** (ergonomie, thèmes, arpégiateur / séquenceur, modules identiques comme la cassette) ; les modules qui font la couleur de chaque synthé restent dans leur dépôt.

## Où on en est (28 nov. 2026)
- Dernière version fusionnée sur `main` (30 nov. 2026) : **v30** (FM de filtre propre, ENV 3 bouclable, LINK retiré, WAVEFOLDER en module du rack, aftertouch poly, NOISE / SYMMETRY / vélocité, macros renommables ; **interface v30 définitive** : MATRIX et SETTINGS en onglets, page ARP en colonne, pistes à la demande, flèches et valeurs dans le rack, oscilloscope stable ; patchbay retirée d'Orage, gardée dans Orage FX ; runtime C++ intégré /MT). Code de l'ancienne interface encore présent mais inatteignable dans le synthé (`modern::on` forcé). Ses goûts : il veut garder l'**âme** d'Orage (plaques, métal, couleurs des câbles), pas un look générique. Avant : **v29** (VCO MS-10 en modèle « circuit » sans vaguelettes, validé à l'oscilloscope ; DRIVE transparent à 0 ; Init à DRIVE 0). Avant : **v28** (VCO MS-10 tiré de ses enregistrements, HPF K-2 Rev 1, potard CHARACTER). Mesures : `C:\Dev\MS10-K2-mesure` (RAPPORT.md).
- Avant : **v27** (catégorie Organ, 5 presets ; accent du menu clic droit). Avant : **v26** (séquenceur CTRL+D / CTRL+Z + sélection, grille NOTE STEPS lisible, LFO animés, en-tête rangé, patchbay rangée, ON/OFF sans reset, arpèges plus tenus). Avant : v25 (TAPE) et v24 (Chord Seq).
  Code partagé : `FoudreAccords.h` et `FoudreTape.h` de **Foudre-Core** (FetchContent, figé sur un commit dans `CMakeLists.txt`). Banc d'essai : `C:\Dev\Foudre-Core\build\banc\FoudreBanc_artefacts\Release\foudre-banc.exe` ; captures : `foudre-banc capture <vst3> --onglet 1` (le plugin lit `FOUDRE_ONGLET`), `FOUDRE_PATCH=1` ouvre la patchbay.
- Piège du banc : `--programme N` = index dans `kFactory`, 0 = **Init**.
- CMake n'est pas dans le PATH : `C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`. Pas de g++ local : `tools/tests/run.sh` tourne sur GitHub ; en local, compiler chaque test sans JUCE avec `cl /std:c++17 /O2 /EHsc /D_USE_MATH_DEFINES /I..\..\Source /I<build>\_depsoudrecore-src\core` apres `vcvars64.bat` (Visual Studio 18). Piege : MSVC pardonne un `#include` manquant (ex. `<atomic>`) que g++ refuse.
- À vérifier par lui : CTRL+D / CTRL+Z reçus par Ableton (sinon : petits boutons UNDO / REDO / DUP).
- Ses goûts : adore les 12 modules et l'arpégiateur / séquenceur ; joue en thème ORIGINAL ; la patchbay l'intéresse de moins en moins.
- Idées discutées, pas commencées (lui demander par quoi commencer) :
  - thèmes clairs : plus de contraste ;
  - patchbay en mode avancé (rack en simple chaîne par défaut, projets intacts) ;
  - son un peu « mat » comparé à l'Hydrasynth : mesurer le spectre (suréchantillonnage, modèle analogique, lampes) avant de corriger, éventuellement un réglage de brillance neutre par défaut ;
  - dépôt Foudre-Core (voir plus haut).
