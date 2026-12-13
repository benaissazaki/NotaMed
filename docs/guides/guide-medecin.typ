#import "style.typ": *
#show: guide.with(title: "Guide du médecin", subtitle: "Vos consultations, sans la paperasse.", size: 11.5pt)

= Ajouter un nouveau patient

#steps(
  [Cliquez sur *Patients*, à gauche.],
  [Cliquez sur *Nouveau patient*.],
  [Remplissez son dossier. Seuls le nom et le prénom sont obligatoires.],
  [Cliquez sur *Enregistrer*.],
)
#v(3pt)
#shot("nouveau-patient", 174mm, marks: ((1, 0.2, 0.3), (2, 0.485, 0.08), (3, 0.742, 0.3), (4, 0.972, 0.07)))

= Chercher un patient

#grid(columns: (auto, 1fr), column-gutter: 9mm,
  shot("recherche", 72mm, marks: ((1, 0.93, 0.265), (2, 0.93, 0.62))),
  {
    v(4mm)
    steps(
      [*Tapez le début de son nom.* Quelques lettres suffisent~: la liste se réduit à mesure. Vous pouvez aussi taper sa date de naissance ou son téléphone.],
      [*Cliquez sur le patient* pour ouvrir son dossier.],
    )
    v(3mm)
    [Pour revoir tous vos patients, effacez ce que vous avez tapé.]
  },
)

#pagebreak()

= Faire une nouvelle consultation

#grid(columns: (1fr, auto), column-gutter: 8mm,
  {
    steps(
      [*Ouvrez le dossier du patient*, cliquez sur *Consultations*, puis sur *Nouvelle consultation*.
        #v(1pt)
        #shot("consultations", 74mm)],
      [*Écrivez les symptômes et les maladies.* La date du jour est déjà remplie.],
      [*Ajoutez un médicament.* Tapez le début du nom, puis choisissez-le dans la liste.
        #v(1pt)
        #shot("medicaments", 74mm)
        #v(1pt)
        S’il n’y est pas, tapez son nom en entier~: il sera ajouté à votre liste.],
      [*Écrivez la quantité.* Pour un autre médicament, cliquez sur *Ajouter un médicament*.],
      [*Cliquez sur Enregistrer.*],
    )
  },
  {
    shot("consultation", 84mm, marks: ((2, 0.895, 0.375), (3, 0.405, 0.76), (4, 0.8, 0.76), (5, 0.935, 0.104)))
    v(2mm)
    block(width: 84mm)[*Même ordonnance que la dernière fois~?* Cliquez sur *Mêmes médicaments que le…*, à droite du titre *Médicaments*~: ils sont repris avec leurs quantités.]
  },
)

= Imprimer l’ordonnance

#grid(columns: (auto, 1fr), column-gutter: 9mm,
  shot("impression", 64mm, marks: ((2, 0.83, 0.3), (3, 0.44, 0.955))),
  {
    v(2mm)
    steps(
      [Une fois la consultation enregistrée, cliquez sur *Imprimer*.
        #v(1pt)
        #shot("enregistree", 84mm, marks: ((1, 0.695, 0.6),))],
      [*Vérifiez l’ordonnance* telle qu’elle sortira.],
      [*Choisissez le papier~:* A5 (demi-page) ou A4. Vérifiez aussi l’imprimante.],
      [Cliquez sur *Imprimer*, en bas de la fenêtre.],
    )
    v(3mm)
    [Pour réimprimer une ancienne ordonnance, ouvrez la consultation dans le dossier du patient, puis cliquez sur *Imprimer*.]
  },
)
