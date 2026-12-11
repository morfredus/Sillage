# Politique de sécurité

([English version](SECURITY.md))

## Versions prises en charge

Seule la dernière version publiée de Sillage reçoit des correctifs. En cas de problème dans une version plus ancienne, vérifier d'abord qu'il existe encore dans la dernière.

## Signaler une faille

Ne **pas** ouvrir d'issue ni de discussion publique pour un problème de sécurité.

Utiliser plutôt le signalement privé de GitHub : sur l'[onglet Security du dépôt](https://github.com/morfredus/sillage/security), cliquer sur *Report a vulnerability*. Seul le mainteneur voit le signalement. Sans compte GitHub, écrire via le profil [morfredus](https://github.com/morfredus) sans mettre les détails dans un lieu public.

Indiquer la version, le système, ce qui a été fait et ce qui s'est passé.

Une réponse viendra dès que possible ; c'est un projet de temps libre tenu par une seule personne, prévoir quelques jours. Une fois la faille corrigée et publiée, le signalement peut être rendu public avec mention de son auteur, sauf préférence pour l'anonymat.

## Ce qui compte

Sillage lit des fichiers qu'il ne contrôle pas : photos, sidecars (XMP, DxO, darktable, Lightcraft), JSON d'une application hôte. Un plantage, un blocage, une erreur mémoire ou une lecture hors limites provoqués par un fichier ou un message forgé est une faille. De même pour tout moyen de faire **écrire** Sillage dans une photo ou un sidecar alors qu'il ne le doit pas.

## Ce qui n'est pas une faille

Une statistique fausse ou une valeur mal lue est une [issue](https://github.com/morfredus/sillage/issues) ordinaire. De même pour un format de métadonnées non pris en charge.
