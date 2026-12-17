#import "style.typ": *
#show: guide.with(title: "Guide du technicien", subtitle: "Comprendre NotaMed et le dépanner.", size: 9.5pt,
  url: "https://github.com/benaissazaki/NotaMed")

#let code(body) = text(font: "Inter", weight: 600, body)
#let rows(..items) = table(columns: (30mm, 1fr), stroke: (x: none, y: 0.4pt + line-grey), inset: (y: 4.5pt, x: 4pt),
  ..items.pos().chunks(2).flatten())

= En bref

NotaMed gère le cabinet du médecin~: patients, consultations, ordonnances. C’est une application Windows 10 (64 bits) ou plus récente, écrite en C++20 avec Qt 6 et QML, qui garde tout dans *une seule base SQLite*. Elle est entièrement locale~: pas de serveur, pas de compte, pas de connexion internet, rien ne sort de l’ordinateur. Elle s’installe sans droits d’administrateur et n’a pas de clé de licence. Le code source, les versions et la documentation sont sur *#link("https://github.com/benaissazaki/NotaMed")*.

= Où sont les choses

#rows(
  [*Programme*], [#code[%LOCALAPPDATA%\\Programs\\NotaMed] : `bin\notamed.exe`, et `licenses\` (mentions légales des logiciels libres utilisés).],
  [*Données*], [#code[%APPDATA%\\notamed\\notamed] : `notamed.sqlite` (la base, avec `-wal` et `-shm` tant que NotaMed tourne), `images\` (le logo), `notamed.log` (démarrages, arrêts, erreurs).],
  [*Sauvegardes*], [Le dossier choisi dans *Réglages › Sauvegardes* (par défaut `Documents\NotaMed`)~: un fichier par jour, « Sauvegarde 2026-12-11.notamed ». Dossier introuvable (clé USB débranchée)~: la copie va dans `backups\` du dossier des données. On garde les 30 dernières, puis une par mois pendant 12 mois (réglable).],
)

Un fichier `.notamed` est lui-même une base SQLite contenant tout, y compris le logo~: il s’ouvre avec n’importe quel outil SQLite (la table `backup_info` dit quand il a été fait).

= Avant de toucher à quoi que ce soit

- *Ne copiez pas `notamed.sqlite` seul pendant que NotaMed tourne* (mode WAL)~: fermez l’application, ou utilisez une sauvegarde.
- *Ne modifiez pas la base à la main.* La structure se met à jour toute seule au démarrage (des « migrations », chacune exécutée une fois, dans `PRAGMA user_version`). Une version plus ancienne refuse une base plus récente.
- *Mettre à jour*~: lancez le nouvel installateur `NotaMed-Setup-<version>.exe` par-dessus (page « Releases » de GitHub). Les données sont conservées, désinstaller aussi.
- NotaMed ne s’ouvre qu’une fois~: relancer ramène la fenêtre déjà ouverte.

= Diagnostiquer

*Commencez par le rapport*~: *Réglages › Support › Créer un rapport*. Il crée « Rapport NotaMed AAAA-MM-JJ HH-MM.txt » sur le Bureau~: version, système, mémoire, écrans, dossier des données et espace libre, état de la base (intacte ou abîmée, version, nombre de patients, de consultations et de médicaments), dossier et état des sauvegardes, imprimantes, et les 60 dernières lignes du journal. Il ne contient *rien* sur les patients.

#table(columns: (46mm, 1fr), stroke: (x: none, y: 0.4pt + line-grey), inset: (y: 4.5pt, x: 4pt),
  [*Ce qu’on voit*], [*Cause probable, et que faire*],
  [« NotaMed ne peut pas s’ouvrir… utilisées avec une version plus récente »], [La version installée est plus ancienne que les données. Installez la dernière version. Rien n’a été supprimé.],
  [« Vos données n’ont pas pu être lues »], [Redémarrez l’ordinateur. Si cela revient, vérifiez l’espace disque et le rapport (« Base : abîmée »). Puis fermez NotaMed, *renommez* (sans supprimer) `notamed.sqlite`, `-wal` et `-shm`, relancez~: une base vide est créée. Faites *Réglages › Sauvegardes › Restaurer une sauvegarde…* et choisissez le dernier fichier `.notamed`.],
  [Bandeau « Aucune sauvegarde dans le dossier… depuis le… » (après 7 jours)], [Le dossier de sauvegarde est introuvable (clé débranchée, lecteur changé). Rebranchez-la, ou choisissez un autre dossier dans *Réglages › Sauvegardes*.],
  [L’ordonnance sort sur la mauvaise imprimante ou au mauvais format], [*Réglages › Ordonnances*~: imprimante et papier (A5 demi-page ou A4). Le rapport liste les imprimantes vues par Windows.],
  [La fenêtre ne s’ouvre pas], [Ouvrez la fin de `notamed.log`. Si besoin, lancez `notamed.exe` depuis une invite de commandes pour voir les messages.],
)

Une *restauration* garde d’abord une copie des données actuelles dans le dossier de sauvegarde (« Sauvegarde avant restauration… »).
