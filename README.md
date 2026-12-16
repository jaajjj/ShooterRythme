<div align="center">

<img src="docs/media/rythm_menu.png" width="100%" alt="Écran titre de Rythme Them Up" />

# Rythme Them Up

**Un FPS de rythme : on tire en musique, et plus on reste dans le tempo, plus l'orchestre s'enrichit.**

<img src="https://img.shields.io/badge/Unreal_Engine-5.8-C1121F?style=flat-square&logo=unrealengine&logoColor=white" alt="Unreal Engine 5.8" />
<img src="https://img.shields.io/badge/C++-C1121F?style=flat-square&logo=cplusplus&logoColor=white" alt="C++" />
<img src="https://img.shields.io/badge/Quartz-C1121F?style=flat-square" alt="Quartz" />
<img src="https://img.shields.io/badge/UQAC-2026-E9C46A?style=flat-square" alt="UQAC 2026" />

[Vidéo](#vidéo) &nbsp;|&nbsp; [Le projet](#le-projet) &nbsp;|&nbsp; [Le jeu](#le-jeu) &nbsp;|&nbsp; [Sous le capot](#sous-le-capot) &nbsp;|&nbsp; [Jouer](#jouer)

</div>

<br>

## Vidéo

Ce jeu s'écoute autant qu'il se regarde : la vidéo montre mieux que n'importe quel GIF comment la musique réagit au joueur.

<div align="center">
<a href="https://youtu.be/zkPIvEPJHp4">
<img src="https://markdown-videos-api.jorgenkh.no/youtube/zkPIvEPJHp4" width="640" alt="Vidéo de présentation de Rythme Them Up" />
</a>
</div>

## Le projet

<table>
<tr>
<td width="50%" valign="top">

**Objectif**

Créer un jeu de rythme dont toute la synchronisation repose sur **Quartz**, l'horloge audio d'Unreal, précise à l'échantillon près.

</td>
<td width="50%" valign="top">

**L'idée**

Mélanger le jeu de rythme et le FPS d'arène : les armes sont des instruments, et chaque tir réussi ajoute de la musique au morceau.

</td>
</tr>
</table>

## Le jeu

On se bat au milieu d'une arène contre des hordes de gobelins et de golems de plus en plus nombreuses. Tirer dans le tempo fait monter le combo, et le combo augmente les dégâts. À chaque palier, une nouvelle piste s'ajoute au morceau. Un tir à côté casse le combo et désaccorde la musique un instant.

<table>
<tr>
<th width="33%">Guitare</th>
<th width="33%">Trompette</th>
<th width="33%">Piano</th>
</tr>
<tr>
<td valign="top">Une onde en cône devant le joueur, idéale contre un groupe.</td>
<td valign="top">Un rayon en ligne droite, longue portée.</td>
<td valign="top">Une onde tout autour du joueur, pour se dégager quand on est encerclé.</td>
</tr>
</table>

Chaque instrument a aussi sa propre piste dans le morceau. Pour survivre, on peut sprinter, glisser (la glissade repousse les ennemis) et déclencher un ralenti qui ralentit aussi la musique.

<table>
<tr>
<td width="50%"><img src="docs/media/rythm_1_combo.gif" width="100%" alt="Combo et notes de musique" /></td>
<td width="50%"><img src="docs/media/rythm_2_combat.gif" width="100%" alt="Combat en rythme" /></td>
</tr>
<tr>
<td align="center"><sub>Le combo monte et les notes partent de l'arme.</sub></td>
<td align="center"><sub>Combat en rythme dans l'arène.</sub></td>
</tr>
</table>

## Sous le capot

<details>
<summary><b>La musique avec Quartz</b></summary>
<br>

`UMusicLayer` est un World Subsystem qui :

- crée une horloge Quartz à partir du BPM du morceau,
- lance toutes les pistes (base, trois paliers de combo, une piste par arme) calées sur la mesure,
- envoie un événement à chaque temps : HUD, réticule et petit coup de FOV de la caméra,
- vérifie si un tir tombe dans le tempo (`IsOnBeat`), en tenant compte de la latence audio réglable par le joueur.

Chaque morceau est décrit par un `UMusicDataAsset` : BPM, mesure, piste de base, pistes de combo, pistes d'armes.

</details>

<details>
<summary><b>Ennemis et vagues</b></summary>
<br>

- Chaque monstre est entièrement décrit par un `UEnemyDataAsset` : mesh, animations, stats.
- `AEnemyWaveSpawner` débloque de nouveaux monstres avec le temps et augmente le nombre d'ennemis jusqu'à un pic de difficulté.
- Les ennemis sont gérés avec un object pooling pour garder de bonnes performances face aux hordes.

</details>

<details>
<summary><b>Stack technique</b></summary>
<br>

Unreal Engine 5.8 | C++ et Blueprints | Quartz | Data Assets, Data Tables | UMG | Git LFS

</details>

## Jouer

Le jeu sera bientôt disponible sur itch.io.

<br>

<div align="center">
<sub>Réalisé en binôme avec Brewen Chausse<br>Sami Hajadi | UQAC 2026</sub>
</div>
