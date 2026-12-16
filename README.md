<h1 align="center">🎸 Rythme Them Up</h1>

<p align="center">
  <img src="docs/media/rythm_menu.png" width="700" alt="Menu principal de Rythme Them Up" />
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Unreal_Engine_5-0E1128?style=for-the-badge&logo=unrealengine&logoColor=white" alt="Unreal Engine 5" />
  <img src="https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++" />
  <img src="https://img.shields.io/badge/Quartz-FF6F00?style=for-the-badge" alt="Quartz" />
  <img src="https://img.shields.io/badge/itch.io-Bientôt-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white" alt="itch.io" />
</p>

<p align="center">
  <em>Un FPS de rythme : tirez en musique, enchaînez les combos et faites jouer tout l'orchestre.</em>
</p>

---

## Contexte du Projet

**Rythme Them Up** est un projet réalisé sous **Unreal Engine 5** en **C++** à l'**UQAC**.

---

## Découvrir le jeu

Le son est au cœur du jeu : regardez la vidéo de présentation pour l'entendre en action !

<div align="center">
  <a href="https://youtu.be/zkPIvEPJHp4">
    <img src="https://markdown-videos-api.jorgenkh.no/youtube/zkPIvEPJHp4" alt="Vidéo de présentation Rythme Them Up" width="600"/>
  </a>
</div>

🎯 **Objectif du projet :** créer un **jeu de rythme** dont toute la synchronisation repose sur **Quartz**, le système d'horloge audio d'Unreal, précis à l'échantillon près.

---

## Le Concept

Vous êtes au centre d'une arène, face à des vagues de monstres de plus en plus nombreuses. Votre arme, c'est **la musique**.

- 🥁 **Tirez sur le temps** : un tir dans le rythme est efficace, un tir à côté casse votre combo et **désaccorde la musique**.
- 🔥 **Montez les combos** : plus vous enchaînez de tirs dans le rythme, plus vos dégâts augmentent… et plus la musique s'enrichit, avec de **nouvelles pistes** qui s'ajoutent à chaque palier.
- 🎺 **Changez d'instrument** : chaque arme a sa propre forme d'attaque **et sa propre piste musicale**.
- ⏳ **Ralenti** : une jauge de slow-motion ralentit le jeu… et la musique.

---

## Les Armes

| Arme | Zone d'attaque |
|:---:|---|
| 🎸 **Guitare** | Une onde **en cône** devant le joueur. |
| 🎺 **Trompette** | Un rayon **en ligne droite**, longue portée. |
| 🎹 **Piano** | Une onde **tout autour** du joueur. |

---

## Fonctionnalités Principales

- 🎼 **Musique dynamique** : une piste de base, des pistes de combo (3 paliers) et une piste par arme, toutes calées sur la même horloge Quartz.
- 🎯 **Jugement du timing** : barre d'erreur (*hit error bar*), réticule et indicateur de battement synchronisés avec la musique.
- 📷 **Caméra au rythme** : un léger coup de FOV sur chaque temps, plus marqué sur le premier temps de la mesure.
- 🏃 **Déplacements nerveux** : sprint et **glissade**, qui repousse les ennemis au passage.
- 👹 **Hordes progressives** : de nouveaux monstres se débloquent avec le temps, et leur nombre augmente jusqu'à un pic de difficulté.
- ⚙️ **Réglages audio** : volume et **calibrage de la latence** pour un timing parfait sur chaque machine.

---

## Aperçu

<p align="center">
  <img src="docs/media/rythm_1_combo.gif" width="420" alt="Combo et notes de musique" />
  <img src="docs/media/rythm_2_combat.gif" width="420" alt="Combat en rythme" />
  <br>
  <i>Le combo grimpe et les notes jaillissent de l'arme · Combat en rythme dans l'arène</i>
</p>

---

## Côté Technique

- **`UMusicLayer`** (World Subsystem) : crée l'**horloge Quartz** à partir du BPM, lance toutes les pistes **quantifiées sur la mesure**, envoie un événement à chaque temps et vérifie si un tir est dans le rythme (`IsOnBeat`), en tenant compte de la latence audio.
- **`UMusicDataAsset`** : BPM, mesure, piste de base, pistes de combo et pistes d'armes.
- **`UEnemyDataAsset`** + **Data Table de vagues** : chaque monstre est entièrement décrit par des données.
- **`AEnemyWaveSpawner`** : apparitions pondérées selon le temps de jeu, avec un **object pooling** des ennemis pour garder de bonnes performances.
- **`URhythmSettings`** : réglages de latence, de tolérance et de volume, sauvegardés dans la configuration.

---

## Stack Technique

- **Moteur :** Unreal Engine 5
- **Langage :** C++ & Blueprints (UMG pour l'interface)
- **Audio :** Quartz (horloge musicale), mixage de pistes dynamique
- **Données :** Data Assets & Data Tables
- **Versioning :** Git + Git LFS

---

## Jouer

🎮 Lien itch.io : *bientôt disponible*
