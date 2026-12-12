# TP2 : vente de pièces détachées autos d'occasion

Projet de Systèmes d'exploitation (USTHB, M1 IV) : un Client, un Magasinier et des Fournisseurs synchronisés par sémaphores System V, avec une file de messages (Qcmd), une mémoire partagée (Tv) et un tube anonyme.

## Compiler et lancer (Linux ou WSL)

```
make
./TP2        # le fichier Fich doit être dans le dossier courant
ipcs         # après l'exécution : aucune file, mémoire ni sémaphore ne reste
```

Résultat attendu avec le `Fich` fourni : 4 véhicules commandés, les 20 clients satisfaits, fin propre.

Le fonctionnement détaillé est expliqué dans [DOCS/EXPLICATION.md](DOCS/EXPLICATION.md).
