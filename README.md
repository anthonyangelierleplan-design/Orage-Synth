# Orage — Foudre Audio

Synthé analogique sauvage (filtres modélisés d'après les circuits) et rack d'effets à lampes. Deux plugins, même design, même dépôt :

- **Orage** (instrument VST3) : synthé 6 voix + rack d'effets. Onglets SYNTH / ARP / EFFECTS / MATRIX / SETTINGS (interface v30 : les matériaux d'Orage, avec la matrice en page entière, les flèches ↑ ↓ et la valeur sous chaque potard dans le rack).
- **Orage FX** (effet VST3) : le rack d'effets seul, pour les pistes audio.

## Installer
Chaque push sur `main` publie `Orage-VST3-Windows.zip` dans la Release **latest** du dépôt.
Dézipper et copier `Orage.vst3` et `Orage FX.vst3` dans `C:\Program Files\Common Files\VST3` (remplacer l'ancienne version : mêmes identifiants, les projets se rouvrent).

## Synthé (onglet SYNTH, rangé selon le trajet du signal)
- **Sources** : 2 VCO SAW / PULSE / TRI / SIN, suréchantillonnés ; modèle **1978** (par défaut : les vraies ondes d'un synthé monophonique de 1978, mesurées note par note), analogique ou numérique propre ; phase libre ou recalée ; hard sync sans repliement, ring, bruit, glide ; vibrato du VCO 1 (LFO AMT, + WHEEL, + AFTER).
- **FM** : linéaire (façon DX) ou exponentielle, FEEDBACK, KEY SCALE, 18 rapports, 17 caractères (CHARACTER) et DICE.
- **Filtres circuit** : RAZOR, LADDER CEM3320, STATE VAR (morph LP / notch / HP) ; passe-haut **façon Rev 1** (6 dB/octave d'un semi-modulaire de la fin des années 70, mesuré ; il crie puis siffle tout seul à fond de PEAK), DRIVE (transparent à 0), KEY TRACK, LFO 2, courbe de réponse en direct. Les trois filtres sonnent **au même volume** à réglage égal (chacun garde son timbre).
- **Enveloppes** ADSR filtre et ampli, plus **ENV 3** libre pour la matrice (avec LOOP : attaque / decay en boucle tant que la touche est tenue) ; **4 LFO** de 0,05 à 1000 Hz, vitesse continue (écran animé ; le S&H montre les vraies valeurs tirées) ; un LFO rapide sur le cutoff donne une vraie FM de filtre. (LINK n'existe plus que pour les anciens projets qui l'utilisaient.)
- **Onglet MATRIX** : 16 routes en lignes (quantité en barre partant du centre, aperçu en direct, filtres OSC / FILTER / FX / ARP), sources réglables en cliquant (LFO, ENV 3, VELOCITY : volume / FM / courbe, AFTERTOUCH : vibrato / FM / courbe / réactivité, WHEEL : vibrato / pitch bend), **8 macros** renommables (clic droit). AFTERTOUCH suit la touche la plus appuyée (aftertouch polyphonique du Hydrasynth). Anneaux de modulation sur les potards (clic droit > Assigner à).
- **KEY ASSIGN** : POLY / MONO / UNISON / SHARE / CHORD, HOLD ; changer de mode ne coupe pas la note.
- **CHARACTER** (panneau MIXER) : l'instabilité d'un vieux synthé de 1978. Chaque touche tombe un peu à côté (hauteur à ±7 cents, niveau à ±1 dB à fond), les potards (cutoff, résonance, PW, accord du VCO 2) dérivent lentement. À zéro : Orage parfaitement stable, comme avant.

## Arpégiateur et séquenceur (onglet ARP)
- Un seul choix **OFF / ARP / SEQ** : ARP joue les touches tenues, SEQ joue les pas mémorisés (transposés par la touche jouée). Les réglages qui ne servent pas dans le mode choisi sont grisés.
- **HOLD** (les notes et le motif continuent quand on lâche les touches ; c'est aussi le HOLD de KEY ASSIGN), **RUN** (le séquenceur et les pistes tournent sans toucher le clavier), **THRU** (les touches jouées sonnent aussi).
- Horloge : **DIVISION** calée sur le tempo (dont 1/4T, 1/8T, 1/16T pour les triolets) ou **HZ (free)** : horloge libre réglée par le potard HZ (grisé sinon) ; TAP TEMPO ; swing, chance, gate.
- Grille de 16 pas (silence / note / accent), **ratchet** et **vitesse** par pas (×1, ×2, ×4, ×½, ×3/2) ; **ALL RATCHET** passe tous les pas au ratchet suivant.
- Grille lisible : numéros des pas au-dessus des cases, pas groupés par 4 (1, 5, 9, 13 en couleur), accent = case plus lumineuse, tête de lecture = cadre blanc ; les pistes de modulation suivent les mêmes groupes.
- **Sélection** : clic (ou glisser) sur les numéros des pas, ou MAJ + clic ; ÉCHAP désélectionne. **CTRL+D** duplique la sélection juste après elle (sans sélection : tout le motif, longueur doublée). **CTRL+Z** annule, **CTRL+Y** (ou CTRL+MAJ+Z) refait : pas, pistes, RANDOM, CLEAR, longueur… (64 retours ; cliquer d'abord dans la grille pour que le plugin reçoive le clavier).
- **Chord Seq** : en SEQ, REC puis jouer ; les notes jouées ensemble (moins de 60 ms d'écart) vont dans le même pas, jusqu'à 6 notes, et le pas affiche le nom de l'accord (Fm7, D♭maj7, C/E…). Bouton **CHORD / 1 NOTE** (1 NOTE = une note par pas, comme avant). Molette sur un pas = transpose l'accord entier.
- 7 modes d'arpège : UP, DOWN, UP-DN, PLAYED, RANDOM, CONVRG, **CHORD** (l'accord entier à chaque pas) ; 1 à 4 octaves.
- **SEQ** : enregistrement pas à pas, calé sur le DAW.
- **8 pistes de modulation** (destination, longueur, glide), aussi sources de la matrice : seules les pistes utilisées s'affichent (+ ADD LANE, X pour retirer), chacune dans son petit module, pas presque carrés. Colonne de gauche : OFF / ARP / SEQ, direction et octaves en boutons, HOLD / RUN / THRU, horloge.

## Effets (onglet EFFECTS / Orage FX)
- 12 modules + **WAVEFOLDER** (il plie chaque note avant le filtre ; en tête du rack quand il sert), rack réordonnable (glisser ou flèches ↑ ↓), bypass par module (ON / OFF = comparaison A/B, les réglages sont gardés ; un module **ajouté** au rack repart de ses réglages neutres) : OCTAVER, DISTORSION (avec incertitude), COLOR, FILTER, DESTROY, COMP (à lampe), SPRING, GATE, BBD DELAY, REVERB (shimmer, freeze), STUTTER, TAPE.
- **Orage FX seulement** : **PATCHBAY** (câbles audio et CV ; retirée d'Orage, où la matrice fait tout) **cachée par défaut** : sans câble, le rack joue les modules dans l'ordre. Le bouton **PATCH** (en haut à droite de l'onglet EFFECTS) la montre ; elle s'ouvre d'elle-même si le projet a des câbles (« PATCH · 3 câbles »). Les sorties de modulation et entrées CV suivent juste sous la liste audio ; les entrées des modules absents du rack sont listées en grisé.
- **Orage FX seulement** : **MODULATION** (LFO 1, LFO 2, S&H, suiveur d'enveloppe) dans un tiroir repliable.
- Faces animées (circuits qui s'allument avec le niveau). Tous les modules démarrent neutres.
- **TAPE** (remplace CASSETTE / VHS) : un magnétophone à cassette calé sur un vrai lecteur mesuré (cassette type I). DRIVE (saturation de bande, 50 % = passe propre du magnétophone de référence, 100 % = passe saturée), ALC (compression automatique d'enregistrement), COLOR (grave en moins, bosse d'aigus vers 8 kHz, plus rien au-dessus de 12 kHz), WOW et FLUTTER (50 % = magnétophone de référence, au-delà : bande qui tangue), HISS (souffle, 100 % = celui du magnétophone de référence, premiers crans discrets), HUM (50 Hz, 10 % = magnétophone de référence), MIX, MONO. Tout à zéro : le son passe sans changement. Les projets d'avant gardent l'ancien CASSETTE dans le même emplacement (bouton « → TAPE » pour changer).

## MIDI et SETTINGS
- **SETTINGS** est un onglet (deux colonnes : son / clavier et MIDI). L'oscilloscope de l'en-tête (clic sur la lampe) est stable : il mesure la période de la note et affiche toujours 2 périodes.
- Carte CC de l'**Hydrasynth** par défaut, MIDI learn par clic droit, reprise SCALE / PICKUP / DIRECT, lissage MIDI, courbe et réactivité de l'aftertouch.
- **MPE** (pression, slide CC74 et bend par note), **profil Osmose CE** (SETTINGS > CONTROLLER).
- Program Change → preset d'usine, pédale de sustain (arpège compris), étendue du pitch bend réglable, macros sur CC 16 à 23.
- **Qualité audio** : Performance / Quality (défaut) / High Fidelity. Réglages globaux sauvés avec le projet, jamais dans les presets.

## Design
- Quatre thèmes : CHAMPAGNE, ARGENT, CUIVRE, ORIGINAL. Flancs en bois, anneaux lumineux, oscilloscope.
- En-tête rangé : MIDI, LOOK, SETTINGS et le moniteur MIDI dans la barre des onglets ; logo, lampe et preset dans l'en-tête (CABLES / PATCH / MODULATION sous le preset, onglet EFFECTS).
- Fenêtre redimensionnable, cran magnétique au zéro des potards, potards crantés pour les choix (MODE, OCTAVE, RATCHET…).
- 93 presets d'usine + Init, dont une catégorie **Organ** (Tonewheel Drive, Gospel Bars, Cathedral Pipes, Transistor Combo, Haunted Harmonium, et les pianos électriques FM E-Piano et Reed Drive) (Orage FX : 7 presets d'effets + Init).

## Pour aller plus loin
- `CHANGELOG.md` : ce qui a changé à chaque version, avec les mesures.
- `KNOWLEDGE.md` : base de connaissances Foudre Audio (pièges, méthodes, checklist avant envoi).
- `tools/tests/LISEZMOI.md` : les tests ; `tools/presets/LISEZMOI.txt` : la génération des presets.

## Compilation
JUCE 8.0.4 (téléchargé par CMake), C++17. GitHub Actions : les tests automatiques d'abord, puis le build Windows ; la Release `latest` n'est publiée que depuis `main`.
En local : `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
