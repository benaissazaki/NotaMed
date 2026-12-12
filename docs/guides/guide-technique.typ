#import "style.typ": *
#show: guide.with(title: "Fiche technique", subtitle: "Installer, sauvegarder et dépanner NotaMed.", size: 10pt)

= Installer et mettre à jour

NotaMed fonctionne sans Internet, sans serveur et sans droits d’administrateur. Il faut Windows 10 (version 1809 ou plus récente) ou Windows 11, en 64 bits.

- *Installer~:* ouvrez la session Windows du médecin, puis lancez `NotaMed-Setup-x.y.z.exe`. Le programme et les données appartiennent à cette session~: une autre session ne les verra pas.
- *Avertissement de Windows~:* l’installateur n’est pas signé, SmartScreen peut donc le bloquer. Vérifiez d’où vient le fichier, puis cliquez sur _Informations complémentaires_ et _Exécuter quand même_.
- *Mettre à jour~:* fermez NotaMed et lancez le nouvel installateur par-dessus. Les données sont conservées. Ne revenez pas à une version plus ancienne~: elle peut refuser d’ouvrir les données.
- *Désinstaller~:* depuis les applications de Windows. Les données restent sur le disque.
- *Sans questions~:* `NotaMed-Setup-x.y.z.exe /VERYSILENT /SUPPRESSMSGBOXES /NORESTART`

= Où se trouve quoi

#pairs(columns: (31mm, 1fr),
  [*Programme*], [`%LOCALAPPDATA%\Programs\NotaMed`],
  [*Données*], [`%APPDATA%\notamed\notamed`],
  [], pairs(columns: (40mm, 1fr),
    [`notamed.sqlite`], [La base~: patients, consultations, médicaments, en-tête. Ne copiez jamais ce fichier pendant que NotaMed est ouvert.],
    [`images\`], [Le logo des ordonnances.],
    [`license.key`], [La clé de licence.],
    [`notamed.log`], [Le journal~: démarrages, fermetures, erreurs. Il repart à zéro à 1~Mo, et l’ancien devient `notamed.log.old`.],
    [`backups\`], [Les sauvegardes de secours, quand le dossier choisi est introuvable.],
  ),
  [*Préférences*], [Registre~: `HKEY_CURRENT_USER\Software\notamed\notamed` (dossier des sauvegardes, imprimante, papier).],
  [*Sauvegardes*], [`Documents\NotaMed`, sauf si un autre dossier est choisi dans _Réglages › Sauvegardes_.],
)

= Les sauvegardes

- *Quand~:* à la première ouverture de la journée, à chaque fermeture, et avec _Sauvegarder maintenant_.
- *Quoi~:* un fichier par jour, `Sauvegarde AAAA-MM-JJ.notamed`, avec toute la base et le logo. La licence et les préférences n’y sont pas. *Le fichier n’est pas chiffré.*
- *Combien~:* les 30 dernières, puis une par mois pendant 12 mois. Cela se règle.
- *Dossier introuvable~:* la sauvegarde va dans `backups\` et la suivante réessaie le dossier choisi. Après 7 jours sans sauvegarde au bon endroit, NotaMed affiche un avertissement.

#important[
  *Attention~: la sauvegarde du jour est remplacée à chaque fois.* Si vous branchez la clé USB sur un NotaMed encore vide, il peut remplacer la bonne sauvegarde du jour par une sauvegarde vide. Avant toute restauration, *copiez d’abord le fichier sur le bureau*, et restaurez cette copie.
]

#pagebreak()

= Restaurer une sauvegarde

+ Copiez le fichier `.notamed` voulu sur le bureau.
+ Dans NotaMed, cliquez sur _Réglages › Sauvegardes › Restaurer une sauvegarde…_ et choisissez la copie. Il faut une licence valide.
+ Vérifiez la date et le nombre de patients affichés, puis confirmez. Toutes les données actuelles sont remplacées~; une copie en est gardée avant, nommée `Sauvegarde avant restauration`.
+ Ouvrez un ou deux dossiers pour vérifier, puis supprimez la copie du bureau~: elle contient des données médicales.

= Changer d’ordinateur

+ *Sur l’ancien~:* branchez la clé USB, cliquez sur _Sauvegarder maintenant_ et fermez NotaMed.
+ *Sur le nouveau, avant d’ouvrir NotaMed~:* copiez la dernière sauvegarde de la clé sur le bureau, puis retirez la clé.
+ *Installez* la même version de NotaMed, ou une plus récente.
+ *Licence~:* une clé peut être liée à un seul ordinateur. Envoyez le _Code de cet ordinateur_ (_Réglages › Licence_) au vendeur pour en recevoir une nouvelle. De même si Windows est réinstallé.
+ *Restaurez* la copie du bureau, comme ci-dessus.
+ *Ensuite seulement,* rebranchez la clé USB et choisissez-la dans _Réglages › Sauvegardes_. Choisissez l’imprimante à la première impression.
+ Une fois tout vérifié, effacez les données de l’ancien ordinateur avant de vous en séparer.

= Dépanner

Commencez par le rapport~: _Réglages › Assistance › Créer un rapport_, ou le même bouton dans la fenêtre d’erreur. Il donne la version, la licence, l’état de la base, l’espace libre, les sauvegardes, les imprimantes et la fin du journal. Il ne contient rien sur les patients.

#pairs(columns: (47mm, 1fr),
  [*Rien ne s’ouvre*], [NotaMed ne s’ouvre qu’une fois. S’il est bloqué, terminez `notamed.exe` dans le Gestionnaire des tâches, puis relancez-le. Sinon, lisez `notamed.log`.],
  [*«~Version plus récente~»*], [Les données viennent d’une version plus récente~: installez la dernière.],
  [*«~Vos données n’ont pas pu être lues~»*], [Redémarrez. Si le message revient, la base est peut-être abîmée~: suivez l’encadré ci-dessous.],
  [*Licence refusée*], [La clé doit être copiée en entier et correspondre au code de cet ordinateur. Vérifiez aussi la date de Windows.],
  [*Aucune imprimante*], [NotaMed utilise les imprimantes de Windows. Imprimez d’abord une page de test depuis Windows.],
)

#v(2pt)
#important[
  *Base abîmée~: repartir de la dernière sauvegarde*
  #v(-2pt)
  + Fermez NotaMed et copiez la dernière sauvegarde sur le bureau.
  + Dans le dossier des données, renommez `notamed.sqlite` en `notamed-abime.sqlite`. *Ne le supprimez pas.* Mettez aussi de côté `notamed.sqlite-wal` et `notamed.sqlite-shm`, s’ils existent.
  + Ouvrez NotaMed~: il démarre vide, avec la licence en place. Restaurez la copie du bureau.
]

= À vérifier à chaque visite

#grid(columns: (1fr, 1fr), column-gutter: 8mm, row-gutter: 7pt,
  ..(
    [La dernière sauvegarde est récente.],
    [Les sauvegardes vont sur la clé USB.],
    [La clé USB est rangée à part le soir.],
    [La licence n’est pas proche de sa fin.],
    [Il reste plusieurs Go libres sur le disque.],
    [Une ordonnance s’imprime correctement.],
  ).map(item => grid(columns: (auto, 1fr), column-gutter: 6pt, checkbox, item)))
