# TP2 : processus Magasinier

## Fichiers

| Fichier | Rôle | Auteur |
|---|---|---|
| `commun.h` | Interface commune : constantes, structures, sémaphores, prototypes | équipe |
| `ipc.c` | Création et destruction des outils IPC, fonctions P et V | équipe |
| `main.c` | Structure générale du cours : créer, fork Client, fork Magasinier, wait, détruire | équipe |
| `magasinier.c` | **Processus Magasinier** | H |
| `client.c`, `fournisseur.c` | **Versions de test seulement**, à remplacer par celles des coéquipiers | (bouchons) |
| `Fich` | Les 20 commandes du cours, une ligne `num_client type_v num_piece` par client | |
| `Makefile` | Compilation | |

Compilation et exécution (Linux ou WSL) : `make` puis `./TP2`. Le fichier `Fich` doit être dans le dossier courant. Sans make : `gcc -Wall -o TP2 main.c ipc.c client.c magasinier.c fournisseur.c`.

## Outils utilisés

System V uniquement : `semget/semctl/semop` (sémaphores), `shmget/shmat` (tampon Tv partagé), `msgget/msgsnd/msgrcv` (file Qcmd), plus `pipe`, `fork`, `wait`, et `malloc/free` pour les listes. Les outils sont créés avec `IPC_PRIVATE` dans `main` avant les `fork`, donc tous les processus héritent des identifiants (pas besoin de `ftok`).

## Contrat que les coéquipiers doivent respecter (commun.h)

- **Qcmd** : on envoie un `struct message` avec `mtype = 1` et la commande dans `cmd`. Taille passée à `msgsnd` : `sizeof(struct commande)`.
- **Fin des commandes** : le Client envoie un dernier message avec `type_v = -1`.
- **Tube** : le Magasinier écrit dans `tube[1]` un `struct commande` par pièce donnée. Le Client lit dans `tube[0]` avec `sizeof(struct commande)`. Quand le Magasinier se termine, il ferme le tube et `read` renvoie 0.
- **Tampon partagé** : `tampon->Tv[M]`, `tampon->cpt` (cases pleines), `tampon->q` (indice de dépôt).
- **Sémaphores** : un seul ensemble `sem_id` avec 3 sémaphores, utilisés avec `P(...)` et `V(...)` :
  - `NVIDE` (initialisé à M) : cases vides pour les fournisseurs ;
  - `MUTEX` (initialisé à 1) : protège `cpt` ;
  - `MUTEXF` (initialisé à 1) : un seul fournisseur à la fois sur `Tv` et `q`.
- **Fournisseur(i)** : il doit faire `P(NVIDE); P(MUTEXF); Tv[q]=i; q=(q+1)%M; V(MUTEXF); P(MUTEX); cpt++; V(MUTEX); exit(0);`. C'est le Magasinier qui le crée par `fork` (le fils ferme le tube avant d'appeler `Fournisseur`).
- Chaque processus se termine par `exit(0)`, pour ne pas revenir dans `main`.

## Fonctionnement du Magasinier

Structures locales (non partagées) :
- `Tcmd[Nv]` : une liste chaînée par type de véhicule, avec les commandes en attente dans l'ordre d'arrivée (ajout en fin de liste, directement grâce au pointeur `Queue[type]` sur le dernier maillon).
- `Tverif[Nv][Np]` : nombre de commandes en attente pour chaque pièce de chaque type.

Boucle principale (pseudo-code du cours, dernière version) :
1. Tant que le client n'a pas fini, on essaie de recevoir une commande sur Qcmd **sans bloquer** (`IPC_NOWAIT`), pour pouvoir surveiller Tv en même temps.
   - `type_v = -1` : on note que le client a fini (`fin_cmd_p`).
   - Sinon on enregistre la commande, puis `Verifier_vehicule` regarde seulement la ligne de ce type dans `Tverif` (une commande ne peut compléter que son propre type). S'il y a au moins une commande pour chaque pièce, on enlève 1 à chaque case et on crée un Fournisseur pour ce type (`nb_cmd++`).
2. On regarde `cpt` sous `MUTEX` au lieu de bloquer sur un sémaphore : si Tv est vide, le Magasinier ne se bloque pas et retourne recevoir des commandes. Si `cpt > 0`, on prend `Tv[t]`, on avance `t`, on décrémente `cpt`, on fait `V(NVIDE)` pour libérer la case, puis `Satisfaire_requetes`.
3. `Satisfaire_requetes` parcourt **une seule fois** la liste du type reçu : pour chaque pièce, la plus ancienne commande est servie (écrite dans le tube), retirée de la liste et libérée.
4. On s'arrête quand le client a fini **et** que tous les véhicules commandés sont reçus (`fin_cmd_p && nb_cmd == 0`). On attend alors les fournisseurs (pas de zombies), on signale et libère les commandes jamais complétées, on ferme le tube et on fait `exit(0)`.

Pourquoi lire `Tv[t]` sans mutex : seul le Magasinier retire des véhicules, et la case reste pleine tant qu'il n'a pas fait `V(NVIDE)`, donc aucun fournisseur ne peut l'écraser.

## Choix à signaler

- `nvide` est initialisé à **M** (comme dans la dernière diapo ; la première diapo indiquait 0, ce qui bloquerait tous les fournisseurs).
- Une commande avec un type ou une pièce hors limites est affichée puis ignorée, pour ne pas sortir des tableaux.
- `setbuf(stdout, NULL)` dans `main` : sans ça, un `fork` peut dupliquer des affichages pas encore écrits quand la sortie est redirigée vers un fichier.

## Tests faits

Avec le `Fich` du cours : 4 véhicules commandés et reçus, les 20 clients satisfaits, fin propre, et `ipcs` ne montre plus aucune file, mémoire ni sémaphore après l'exécution (5 exécutions identiques, aucun processus restant). Test complémentaire avec M = 1, un véhicule incomplet et une commande invalide : la commande invalide est ignorée, les 3 commandes restantes sont signalées « non satisfaites » et le programme se termine quand même proprement.
