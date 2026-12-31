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
- **Mouvement face au public :** 21 mouvements prêts à l'emploi (petit cercle, ciseaux, vague, éventail, essaim, ballyhoo…) qui restent devant la lyre, avec un aperçu vu du public. Taille en degrés, lyres posées ou accrochées, essai en direct.
- **Faisceau blanc pendant l'essai :** dans la vue 3D, sur les vraies lyres, ou les deux. Seule la lumière est utilisée, et tout revient comme avant à la fin.
- **Vos propres motifs :** appuyez sur « Haut », « Gauche », « Bas »… dans l'ordre voulu, ou dessinez. Les lyres peuvent suivre en direct.

### Couleurs
- **Créer toutes les couleurs** (bouton palette de l'onglet Fonctions) : une scène par couleur pour tous les projecteurs, RVB ou roue de couleurs, sans toucher à l'intensité.
- **Matrice RVB** : le choix « Tous mes projecteurs RVB » crée le groupe d'appareils nécessaire.
- **Outil couleur** dans l'éditeur de scènes, avec blanc, ambre et UV.
- **Filtres** : une liste de couleurs prêtes à l'emploi, avec recherche.
- **Palettes** : enregistrez vos couleurs pour les réutiliser.

### Tempo et mode auto
- **Un tempo général** (bouton métronome de la barre d'outils) : donné par la musique, tapé à la main (bouton TAP) ou reçu d'une horloge MIDI.
- **Mode auto** : une couleur, un mouvement et un effet jouent ensemble, et chacun change à son rythme.
- **Effets au tempo** : mouvements, matrices et chasers peuvent suivre le tempo.

Pour la musique, choisissez la carte son à côté de « Musique (entrée audio) » : la barre de niveau doit bouger avec le son. Un tempo de plus de 160 est compté par deux temps.

**Utiliser le mode auto** (bouton métronome) :
1. Donnez le tempo : musique, TAP ou nombre.
2. Cliquez sur « Remplir avec mes fonctions ». Le logiciel regarde ce que fait chaque fonction et la range dans la bonne liste :
   - **Couleurs** : les scènes qui changent surtout la couleur.
   - **Mouvements** : les EFX et les scènes qui placent les projecteurs.
   - **Effets et éclairage** : les matrices RVB et les chasers qui allument et éteignent.
3. Retirez ce que vous ne voulez pas. Les strobes, les noirs et les scènes qui font plusieurs choses à la fois ne sont jamais ajoutés tout seuls.
4. Choisissez « Changer tous les » 1 à 64 temps pour chaque liste, puis « Démarrer le mode auto ». La ligne en cours est en gras.

Si rien ne s'allume, ajoutez une scène d'éclairage dans « Effets et éclairage ». Le mode auto est une collection nommée « Mode auto » : elle s'enregistre dans le projet et se place sur un bouton de la console virtuelle.

### Console virtuelle
- **Bibliothèque d'icônes** : plus de 110 icônes (lecture, directions, mouvements, couleurs, lumière, spectacle). En mode conception : clic droit sur un bouton, « Icône », puis « Bibliothèque d'icônes… ». Le texte du bouton peut être masqué.

### Télécommande web
- **Un bouton dans la barre d'outils** allume et éteint la télécommande, sans ligne de commande.
- **Depuis un téléphone ou une tablette** sur le même réseau : ouvrez l'adresse affichée et tapez le code.
- **Votre propre code** (6 à 12 chiffres) : il peut être gardé dans le projet, et la télécommande s'allume alors à son ouverture. Toute personne qui a le fichier du projet peut lire ce code.
- **Pavé XY** : il se pilote au doigt, avec ses préréglages.
- **La console s'ajuste à l'écran** et se reconnecte seule après une coupure.

À utiliser sur un réseau de confiance : la connexion n'est pas chiffrée. Si Windows demande l'autorisation du pare-feu, acceptez pour les réseaux privés seulement.

### Projecteurs
- **Fiches ajoutées** : le matériel d'EL DJ Sono est livré avec le logiciel. Vos fiches personnelles restent prioritaires.

### Moniteur 2D
- **Quatre vues :** de dessus, de face, côté gauche et côté droit.
- **Gobos** affichés sur les projecteurs.

### Moniteur 3D
- **Scène en 3D :** faisceaux, couleurs et gobos en direct. Ouvrez le Moniteur, puis cliquez sur « Vue 3D ».
- **Un modèle par type d'appareil :** lyres, PAR, barres, panneaux, derby, multi-faisceaux, théâtre, effets, fumée. Il se choisit dans l'éditeur de projecteurs, liste « Type ». Sans choix, le logiciel le devine d'après la fiche. Redémarrez le logiciel après avoir modifié une fiche.
- **Effets animés :** dessins et rayons des lasers (motif, couleur, taille, position, rotation), faisceaux tournants des effets de club, fumée, CO2, étincelles, flammes, confettis, bulles et ventilateur. Ils suivent les canaux de l'appareil. Les LED Wings projettent leurs anneaux de couleur, une fleur par optique. Leur notice ne décrit pas les 25 motifs : seuls les motifs avec une couleur dans la fiche sont sûrs, les autres sont approchés.
- **Objets de scène :** 70 objets pour monter votre propre scène (trépieds à barre, ponts, tables, régie DJ, enceintes, racks, praticables, rideaux, tentes, public). Cherchez, ajoutez, puis réglez la place, l'angle et la taille. Sélectionnez une table avant d'ajouter un contrôleur pour le poser dessus.
- **Fiches incomplètes :** les couleurs et les strobes sont aussi reconnus d'après le texte de la fiche.
- **Quatre décors :** sol simple, boîte, scène rock et théâtre.
- **Déplacer :** clic pour sélectionner, puis glisser ou flèches du clavier pour aller sur les côtés, monter et descendre. Avec Maj : rapprocher ou éloigner. Ctrl + flèches : petits pas de 1 cm. Le panneau de droite a les mêmes boutons. Rien ne descend sous le sol, ni ne traverse les murs du décor « Boîte ».
- **Vue :** bouton droit pour tourner, bouton du milieu pour décaler, molette pour zoomer.
- **Réglages :** qualité, fumée et lumière ambiante.
- **Positions communes** avec la vue 2D.

Limites actuelles de la 3D : la qualité basse n'affiche pas les faisceaux, et les barres LED classées « LED Bar » sont montrées sans faisceau. Les motifs des lasers sont reconnus d'après leur nom dans la fiche, sinon un motif proche est choisi. Leurs programmes automatiques sont montrés par un dessin qui tourne. Les faisceaux s'arrêtent au sol, aux murs et aux objets, sauf en qualité basse. La 3D demande une carte graphique compatible OpenGL 3.3 ; sans elle, le reste du logiciel fonctionne.

### Affichage
- **Noir ou blanc :** choisissez les couleurs du logiciel depuis la barre d'outils.

## Mises à jour

Au démarrage, le logiciel regarde si une version plus récente existe et propose de l'installer. Rien ne s'affiche sans Internet, ni en mode Production. Sur Mac, il reste à glisser la nouvelle version dans Applications.

## Publier une nouvelle version

1. Sur GitHub, ouvrez **Releases**, puis **Draft a new release**.
2. Créez une étiquette du type `v1.0.1` et publiez.
3. GitHub fabrique les fichiers Windows, Linux et Mac, puis les ajoute à la release.

Pour un essai sans publier : **Actions > Fabrication > Run workflow**, puis choisissez le système.

## Licence et auteurs

EL DJ Sono DMX est une version modifiée de [QLC+](https://www.qlcplus.org/), créé par Heikki Junnila, Massimo Callegari et leurs contributeurs. Il est distribué sous licence Apache 2.0 (voir [COPYING](COPYING)). Ce n'est pas une version officielle de QLC+. Les fichiers modifiés le signalent dans leur en-tête ou dans la liste ci-dessous, et la comparaison avec le premier commit (QLC+ 4.14.4 d'origine) montre chaque changement.

Modifiés sans en-tête : traductions `ui/src/qlcplus_*.ts`, fichiers `CMakeLists.txt`, `variables.cmake` et `qlcconfig.h.*`, installateurs de `platforms/` et `debian/`, icônes `resources/icons/*qlcplus*`, scène 3D de `ui/src/monitor/view3d/`, serveur web de `webaccess/src/qhttpserver/`, styles `webaccess/res/*.css`, modèles 3D `resources/meshes/fixtures/*.dae`, éditeur `fixtureeditor/fixtureeditor.ui` et `fixtureeditor_fr_FR.ts`, schéma `resources/schemas/fixture.xsd`, `FixturesMap.xml`.

Les installateurs contiennent des logiciels tiers : voir [LICENCES-TIERCES.md](LICENCES-TIERCES.md). Le logo et le nom « EL DJ Sono » ne sont pas couverts par la licence Apache.
