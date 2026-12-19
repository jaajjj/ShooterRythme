# Rythem Up

Le plus simple pour comprendre le jeu, c'est la vidéo, avec le son :

<a href="https://youtu.be/zkPIvEPJHp4"><img src="https://markdown-videos-api.jorgenkh.no/youtube/zkPIvEPJHp4" width="640" alt="Vidéo de présentation de Rythem Up" /></a>

Rythem Up est un FPS de rythme fait sous Unreal Engine 5 en C++, pour un cours à l'UQAC (2026).

On est dans une arène et des gobelins et des golems arrivent de plus en plus nombreux. Quand on tire dans le tempo, le combo monte et les dégâts avec. À chaque palier, une piste s'ajoute à la musique. Si on rate le temps, le combo retombe et la musique se désaccorde un instant.

La synchronisation repose sur Quartz, l'horloge audio d'Unreal, qui est précise à l'échantillon. Le décalage audio se règle dans les options.

Les trois armes sont des instruments, chacun avec sa piste dans le morceau. La guitare envoie une onde en cône, la trompette un rayon à longue portée, et le piano une onde tout autour du joueur. On peut aussi sprinter, glisser pour repousser les ennemis et lancer un ralenti qui ralentit la musique en même temps (à 0:36 dans la vidéo).

<img src="docs/media/rythm_1_combo.gif" width="420" alt="Combo et notes de musique" /> <img src="docs/media/rythm_2_combat.gif" width="420" alt="Combat en rythme" />

<img src="docs/media/rythm_3_ralenti.gif" width="640" alt="Le ralenti" />

On peut le télécharger sur itch.io (Windows) : https://imas-01.itch.io/rythme-them-up

Fait en binôme avec Brewen Chausse.
