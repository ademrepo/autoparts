# TP2 : explication du code final

## Fichiers

| Fichier | Contenu | Responsable |
|---|---|---|
| `commun.h` | constantes, structures, sémaphores, prototypes (**le contrat**) | toute l'équipe |
| `ipc.c` | création/destruction des IPC, `P()`, `V()`, `Erreur()` | toute l'équipe |
| `main.c` | structure générale du prof | toute l'équipe |
| `magasinier.c` | processus Magasinier | H |
| `client.c` | processus Client | coéquipier 1 |
| `fournisseur.c` | processus Fournisseur | coéquipier 2 |
| `Fich`, `Makefile` | les 20 commandes de test, compilation | |

## Fonctionnement

**Client.** Une seule boucle, celle du prof : tant que `Fich` n'est pas fini ou qu'il reste des commandes sans réponse, il envoie (au hasard) la commande suivante dans Qcmd, envoie `-1` une fois à la fin, et lit un résultat dans le tube s'il y en a un.

**Magasinier.**

- Reçoit sans bloquer (`msgrcv` avec `IPC_NOWAIT`), seule l'erreur `ENOMSG` est ignorée.
- `Tcmd[Nv]` : une liste chaînée par type, dans l'ordre d'arrivée, avec `Queue[Nv]` sur le dernier noeud. `Tverif[Nv][Np]` : commandes en attente par type et par pièce.
- Quand la ligne du type n'a plus de 0, `Verifier_vehicule` la décrémente et un Fournisseur est créé par `fork`.
- Teste `cpt` sous `MUTEX` ; prend `Tv[t]`, avance `t`, décrémente `cpt`, `V(NVIDE)`, puis `Satisfaire_requetes` : écrit les Np plus anciennes commandes (une par pièce), puis un seul `cpt_tube += Np`.
- S'arrête quand `fin_cmd_p` et `nb_cmd = 0` ; refuse les commandes restantes, ferme le tube, attend ses Fournisseurs.

**Fournisseur.** Tant que `Agenerer()` échoue, il attend. Puis `P(NVIDE)`, dépôt dans `Tv[q]` sous `MUTEXF`, `cpt++` sous `MUTEX`, et `exit(0)`.

## Synchronisation

`NVIDE` (initialisé à M), `MUTEX` et `MUTEXF` (initialisés à 1).

### Où chaque processus peut se bloquer

| Processus | Opération | Bloque ? | Pourquoi c'est sûr |
|---|---|---|---|
| Client | `msgsnd` | si Qcmd est pleine (voulu) | le Magasinier la vide jusqu'au message de fin |
| Client | `read` du tube | non | fait seulement si `cpt_tube > 0`, et le `write` précède toujours `cpt_tube++` |
| Magasinier | `msgrcv` | non | `IPC_NOWAIT` |
| Magasinier | attente d'un véhicule | non | teste `cpt` sous `MUTEX`, aucun `P` sur Tv |
| Magasinier | `write` dans le tube | seulement si le tube est plein | impossible avec 20 commandes |
| Magasinier | `wait` final | brièvement (voulu) | tous les véhicules sont reçus |
| Fournisseur | `P(NVIDE)` | si Tv est plein (voulu) | le Magasinier vide Tv tant qu'il attend des véhicules |
| tous | `P(MUTEX)`, `P(MUTEXF)` | très brièvement | sections critiques sans `printf` ni appel bloquant |
| main | deux `wait` | oui (voulu) | les IPC sont détruits après la fin des fils |

Pourquoi lire `Tv[t]` sans mutex : seul le Magasinier retire, et la case reste réservée tant qu'il n'a pas fait `V(NVIDE)`.

## Pseudo-code et code

### Adaptations au C (commentées dans le code)

| Pseudo-code | Code C | Raison |
|---|---|---|
| `fin(Fich)` | `fin_fich`, rempli par `lire_avance` | `fscanf` ne découvre la fin qu'en essayant de lire : on garde une ligne d'avance |
| `envoyer(Qcmd, mess)`, `recu(Tube, mess)` | `envoyer(mess)`, `recu(&mess)` | `qcmd_id` et `tube` sont globaux ; `mess` est rempli par pointeur |
| `Verifier_vehicule()` | `Verifier_vehicule(type_v)` | seul le type de la dernière commande peut devenir complet |
| `Créer(Fournisseur(type_v))` | `fork` puis `Fournisseur(type_v)` dans le fils | |
| `Repeter ... Jusqu'à (c)` | `do ... while (!(c))` | |
| `attendre(delai)` | `sleep(delai)` | |
| `nvide`, `mutex`, `mutexf` | `P(NVIDE)`, `P(MUTEX)`, `P(MUTEXF)` | un seul ensemble de sémaphores System V |
| `Tv`, `cpt`, `q` | champs de `*tampon` | mémoire partagée |
| `Créer_...(...)`, « Détruire tout » | `Creer_...()`, `Detruire_...()` | pas d'accents en C, identifiants globaux |

### Ajouts au pseudo-code (marqués « ajout » dans le code)

| Ajout | Pourquoi |
|---|---|
| `cpt_tube` (mémoire partagée, sous `MUTEX`) | le Client sait s'il y a un résultat sans se bloquer sur `read` |
| `REFUS`, `Refuser_cmd` | chaque commande reçoit une réponse, sinon `nb_cmd` ne revient pas à 0 |
| `Commande_valide` | un type ou une pièce hors limites ferait sortir des tableaux |
| ligne de `Fich` de type -1 ignorée | elle serait prise pour la fin des commandes |
| `Fich` absent : envoi de -1 | sinon le Magasinier ne s'arrête jamais |
| envoi de -1 après la boucle si `envoye_f = 0` | la condition `non fin(Fich) ou nb_cmd <> 0` peut sortir avant l'envoi (bloquant avec un `Fich` vide) |
| `Liberer_commandes_restantes` | répond aux commandes jamais complétées et libère la mémoire |
| `wait` des Fournisseurs, `close` du tube, `exit(0)` des fils | pas de zombies, chaque fils s'arrête proprement |
| vérification des appels système (`Erreur`, `perror`) | un échec ne passe pas inaperçu |

## Choix à signaler

- `nvide` est initialisé à **M** (une diapo indiquait 0, ce qui bloquerait tous les fournisseurs).
- `num_v_atteint` revient à **-1** (0 est un vrai type).
- `q` est en mémoire partagée.

### Limites connues

- Si une création d'IPC ou un `fork` échoue dans `main`, les outils déjà créés restent.
- Si le Client ou le Magasinier meurt sur une erreur, l'autre boucle sans fin.
- Tube plein et Qcmd pleine en même temps : interblocage théorique, impossible avec 20 commandes.
- Une ligne mal formée de `Fich` est considérée comme la fin du fichier.

## Compiler et tester

```
make          # compile avec -Wall -Wextra
./TP2         # Fich doit être dans le dossier courant
ipcs          # après l'exécution : aucune file, mémoire ni sémaphore
ps            # aucun processus TP2 restant
```

Résultats sur le code final (WSL Ubuntu, gcc 15) : aucun warning ; 10 exécutions normales avec 4 véhicules et 20 clients satisfaits ; `ipcs` vide et aucun processus restant. Cas limites (dernière ligne de `Fich` modifiée, timeout 30 s) : pièce 9 et type 7 : 15 satisfaits, 5 refusés ; type -1 : 15 satisfaits, 4 refusés, 1 ligne ignorée ; `Fich` vide ou absent : fin propre. AddressSanitizer et LeakSanitizer : aucun rapport (valgrind non installé).

Sur Ctrl+C, `main` détruit lui-même les IPC (traitant de SIGINT) et les autres processus meurent avec lui. Si le programme est tué autrement (`kill -9`), supprimer les IPC restants avec `ipcrm -q <id>`, `ipcrm -m <id>`, `ipcrm -s <id>`.
