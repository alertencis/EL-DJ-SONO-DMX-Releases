<p align="center">
  <img src="resources/icons/png/qlcplus.png" alt="Logo EL DJ Sono" height="96" />
</p>

<h1 align="center">EL DJ Sono DMX</h1>
<p align="center"><strong>Le logiciel lumière d'EL DJ Sono, basé sur QLC+ 4.14.4.</strong></p>

L'interface complète de QLC+ 4, avec les bonnes idées de la version 5.

![Vue 3D du Moniteur](captures/vue-3d.png)

## Télécharger

Ouvrez la page **Releases** du dépôt et prenez le fichier de votre système.

| Système | Fichier | Première ouverture |
|---|---|---|
| Windows 10 et 11 (64 bits) | `EL-DJ-Sono-DMX-x.y.z-Windows.exe` | Si Windows affiche un avertissement : « Informations complémentaires », puis « Exécuter quand même ». |
| Linux (64 bits) | `EL-DJ-Sono-DMX-x.y.z-Linux.AppImage` | Rendez le fichier exécutable : `chmod +x EL-DJ-Sono-DMX-*.AppImage`. |
| macOS 15 et plus, Mac Intel | `EL-DJ-Sono-DMX-x.y.z-Mac-Intel.dmg` | Si macOS bloque l'ouverture : Réglages Système > Confidentialité et sécurité > « Ouvrir quand même ». |
| macOS 15 et plus, puce Apple (M1 et suivants) | `EL-DJ-Sono-DMX-x.y.z-Mac-Puce-Apple.dmg` | Si macOS bloque l'ouverture : Réglages Système > Confidentialité et sécurité > « Ouvrir quand même ». |

Pour connaître votre Mac : menu Pomme > « À propos de ce Mac ».

Ces avertissements sont normaux : les fichiers n'ont pas de signature payante.

Sous Windows, le logiciel s'installe dans son propre dossier, à côté d'un QLC+ officiel. Il utilise les mêmes réglages, les mêmes projets `.qxw` et les mêmes projecteurs personnels.

## Fonctions ajoutées à QLC+ 4

### Mouvements (EFX)
- **Vitesse en secondes :** montée, durée du cycle et descente, directement dans l'éditeur.
- **Nouveaux motifs** en plus de ceux d'origine.
- **Mouvements de show :** balayage du public, ciseaux, vague, envol, can-can, ballyhoo… Le décalage entre les lyres se règle tout seul.
- **Zone face au public :** réglez l'angle en degrés (190° par exemple), visez le public, et vérifiez la gauche et la droite sur les vraies lyres.
- **Vos propres motifs :** appuyez sur « Haut », « Gauche », « Bas »… dans l'ordre voulu, ou dessinez. Les lyres peuvent suivre en direct.

### Couleurs
- **Créer toutes les couleurs** (bouton palette de l'onglet Fonctions) : une scène par couleur pour tous les projecteurs, RVB ou roue de couleurs, sans toucher à l'intensité.
- **Matrice RVB** : le choix « Tous mes projecteurs RVB » crée le groupe d'appareils nécessaire.
- **Outil couleur** dans l'éditeur de scènes, avec blanc, ambre et UV.
- **Filtres** : une liste de couleurs prêtes à l'emploi, avec recherche.
- **Palettes** : enregistrez vos couleurs pour les réutiliser.

### Tempo et mode auto
- **Un tempo général** (bouton métronome de la barre d'outils) : donné par la musique, tapé à la main (bouton TAP) ou reçu d'une horloge MIDI.
- **Mode auto** : vos scènes et vos effets s'enchaînent tous les 1 à 64 temps, dans l'ordre ou au hasard. C'est un chaser normal nommé « Mode auto » : il s'enregistre dans le projet et se place sur un bouton de la console virtuelle.
- **Effets au tempo** : mouvements, matrices et chasers peuvent suivre le tempo.

Pour la musique, choisissez l'entrée audio dans l'onglet Entrées/Sorties. Un tempo de plus de 160 est compté par deux temps.

### Console virtuelle
- **Bibliothèque d'icônes** : plus de 110 icônes (lecture, directions, mouvements, couleurs, lumière, spectacle). En mode conception : clic droit sur un bouton, « Icône », puis « Bibliothèque d'icônes… ». Le texte du bouton peut être masqué.

### Télécommande web
- **Un bouton dans la barre d'outils** allume et éteint la télécommande, sans ligne de commande.
- **Depuis un téléphone ou une tablette** sur le même réseau : ouvrez l'adresse affichée et tapez le code à 6 chiffres.
- **La console s'ajuste à l'écran** et se reconnecte seule après une coupure.

À utiliser sur un réseau de confiance : la connexion n'est pas chiffrée. Si Windows demande l'autorisation du pare-feu, acceptez pour les réseaux privés seulement.

### Projecteurs
- **Fiches ajoutées** : le matériel d'EL DJ Sono est livré avec le logiciel. Vos fiches personnelles restent prioritaires.

### Moniteur 2D
- **Quatre vues :** de dessus, de face, côté gauche et côté droit.
- **Gobos** affichés sur les projecteurs.

### Moniteur 3D
- **Scène en 3D :** faisceaux, couleurs et gobos en direct. Ouvrez le Moniteur, puis cliquez sur « Vue 3D ».
- **Quatre décors :** sol simple, boîte, scène rock et théâtre.
- **Souris :** clic pour sélectionner, glisser pour déplacer, Maj + glisser pour la profondeur, bouton droit pour tourner, molette pour zoomer.
- **Réglages :** qualité, fumée et lumière ambiante.
- **Positions communes** avec la vue 2D.

Limites actuelles de la 3D : la qualité basse n'affiche pas les faisceaux, les barres LED à faisceaux sont montrées sans faisceau et les lasers ne sont pas affichés. La 3D demande une carte graphique compatible OpenGL 3.3 ; sans elle, le reste du logiciel fonctionne.

## Mises à jour

Au démarrage, le logiciel regarde si une version plus récente existe et propose de l'installer. Rien ne s'affiche sans Internet, ni en mode Production. Sur Mac, il reste à glisser la nouvelle version dans Applications.

## Publier une nouvelle version

1. Sur GitHub, ouvrez **Releases**, puis **Draft a new release**.
2. Créez une étiquette du type `v1.0.1` et publiez.
3. GitHub fabrique les fichiers Windows, Linux et Mac, puis les ajoute à la release.

Pour un essai sans publier : **Actions > Fabrication > Run workflow**, puis choisissez le système.

## Licence et auteurs

EL DJ Sono DMX est une version modifiée de [QLC+](https://www.qlcplus.org/), créé par Heikki Junnila, Massimo Callegari et leurs contributeurs. Il est distribué sous licence Apache 2.0 (voir [COPYING](COPYING)). Ce n'est pas une version officielle de QLC+. Les fichiers modifiés le signalent dans leur en-tête ou dans la liste ci-dessous, et la comparaison avec le premier commit (QLC+ 4.14.4 d'origine) montre chaque changement.

Modifiés sans en-tête : traductions `ui/src/qlcplus_*.ts`, fichiers `CMakeLists.txt`, `variables.cmake` et `qlcconfig.h.*`, installateurs de `platforms/` et `debian/`, icônes `resources/icons/*qlcplus*`, scène 3D de `ui/src/monitor/view3d/`, serveur web de `webaccess/src/qhttpserver/`, styles `webaccess/res/*.css`, `FixturesMap.xml`.

Les installateurs contiennent des logiciels tiers : voir [LICENCES-TIERCES.md](LICENCES-TIERCES.md). Le logo et le nom « EL DJ Sono » ne sont pas couverts par la licence Apache.
