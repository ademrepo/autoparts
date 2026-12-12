# Contexte pour l'agent IA : TP2 Systèmes d'exploitation (USTHB)

> **À l'agent IA qui lit ce fichier.** Ton utilisateur est membre d'une équipe de 3 étudiants. Chacun écrit un processus d'un même programme C. Ce document contient tout ce qu'il faut savoir (tu n'as pas accès au sujet PDF ni aux diapos du prof). Les décisions ci-dessous ont été prises en équipe : **respecte-les**. Si tu penses qu'une règle doit changer (contrat `commun.h`, outils, structure), **demande d'abord à ton utilisateur** au lieu de modifier quoi que ce soit, car les deux autres codes en dépendent. Ne fais aucune supposition silencieuse : si un point n'est pas couvert ici, pose la question.

## 1. Sujet

Gestion de la vente de pièces détachées autos d'occasion. Thème : synchronisation et communication de processus sous UNIX (création de processus, mémoire partagée, sémaphores, files de messages, tubes anonymes). Affichage textuel seulement (`printf`) pour suivre le fonctionnement.

- **Client** : un seul processus qui représente N clients. Les commandes de tous les clients sont dans le fichier `Fich` (une par client). Il les envoie au Magasinier dans la file de messages **Qcmd**, puis reçoit les pièces dans le **Tube** et déclare chaque client satisfait.
- **Magasinier** : n'a aucune pièce. Il enregistre les commandes localement. Dès que les commandes d'un type de véhicule couvrent ses Np pièces, il crée (par `fork`) un processus **Fournisseur** pour ce type. Quand le véhicule arrive dans le tampon partagé **Tv**, il le démonte et envoie les pièces aux clients dans le Tube, dans l'ordre d'arrivée des commandes.
- **Fournisseur(i)** : après quelques tentatives, dépose le véhicule de type i dans Tv, puis se termine.

```
Fich --> Client --(Qcmd)--> Magasinier --(Tube)--> Client
                                ^
                                | Tv (tampon partagé de taille M)
              Fournisseur 1, Fournisseur 2, ..., Fournisseur i   (créés par le Magasinier)
```

Paramètres : **N = 20** clients, **M = 3** cases dans Tv, **Nv = 4** types de véhicules, **Np = 5** pièces par véhicule. Le code doit fonctionner pour n'importe quelles valeurs : toujours utiliser les constantes.

Structures : Qcmd et Tube transportent `(num_client, type_v, num_piece)` ; Tv contient `(type_v)`. `num_client` ∈ [0..N-1], `type_v` ∈ [0..Nv-1], `num_piece` ∈ [0..Np-1].

Données de test (`Fich`, une ligne `num_client type_v num_piece` par client) :

```
0 0 0   1 0 1   2 0 2   3 1 0   4 2 1
5 0 3   6 0 4   7 1 1   8 1 2   9 1 3
10 2 0  11 1 4  12 2 2  13 2 3  14 3 0
15 2 4  16 3 1  17 3 2  18 3 3  19 3 4
```

Résultat attendu : 4 véhicules commandés (un par type), 20 clients satisfaits, fin propre.

## 2. Synchronisation

| Sémaphore | Init | Rôle |
|---|---|---|
| `NVIDE` | M | cases vides de Tv (les fournisseurs attendent dessus) |
| `MUTEX` | 1 | accès exclusif à `cpt` et `cpt_tube` |
| `MUTEXF` | 1 | accès exclusif des Fournisseurs à `Tv` et `q` |

Mémoire partagée : `Tv[M]`, `cpt`, `q`, `cpt_tube`. `t` (indice de retrait) est local au Magasinier. **Pas de sémaphore « plein »** : le Magasinier ne se bloque jamais sur Tv.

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

## 3. Pseudo-code du prof (à suivre)

### Client

```
mess: (num_client, type_v, num_piece);
entier nb_cmd := 0;    // commandes envoyées et pas encore satisfaites
entier envoye_f := 0;
Debut
Ouvrir(Fich);
Tantque non fin(Fich) ou (nb_cmd <> 0) Faire
    Si non fin(Fich) Alors
        Si Agenerer() Alors       // Agenerer() renvoie un booléen (hasard)
            lire(Fich, mess); envoyer(Qcmd, mess); nb_cmd := nb_cmd + 1
        Fsi
    Sinon
        Si (envoye_f = 0) Alors
            mess.type_v := -1; envoyer(Qcmd, mess);   // -1 = fin des commandes
            envoye_f := 1
        Fsi
    Fsi;
    Si recu(Tube, mess) Alors
        Afficher_Satisfaire(mess); nb_cmd := nb_cmd - 1;
    Fsi;
Fait;
Fermer(Fich)
Fin.
```

### Fournisseur

```
Processus Fournisseur(i : entier)   // i = type du véhicule commandé
Debut
Tant que non Agenerer() Faire attendre(delai) Fait;
P(nvide);
P(mutexf); Tv[q] := i; q := (q+1) mod M; V(mutexf);
P(mutex); cpt := cpt+1; V(mutex)
Fin.
```

### Magasinier

```
Repeter
  Si non fin_cmd_p Alors
    Si recu(Qcmd, mess) Alors          // réception NON bloquante
      Si mess.type_v <> -1 Alors
        Enregistrer_cmd(mess); num_v_atteint := Verifier_vehicule();
        Si num_v_atteint <> -1 Alors
          Créer(Fournisseur(mess.type_v)); nb_cmd := nb_cmd+1; num_v_atteint := -1
      Sinon fin_cmd_p := vrai
  P(mutex);
  Si cpt <> 0 Alors V(mutex); type_v := Tv[t]; t := (t+1) mod M;
                    P(mutex); cpt := cpt-1; V(mutex); V(nvide);
                    nb_cmd := nb_cmd-1; Satisfaire_requetes(type_v)
  Sinon V(mutex)
Jusqu'à (fin_cmd_p et nb_cmd = 0)
```

### main

```
Créer_et_initialiser_sémaphores(nvide, mutex, mutexf);
Créer_files_messages(Qcmd);
Créer_et_attacher_tampon_et_cpt(Tv, cpt, q);
Créer_tube(tube);
id = fork(); si id == 0 : Client();
id = fork(); si id == 0 : Magasinier();
wait(0); wait(0);
Détruire tout.
```

### Incohérences des diapos déjà tranchées

- Une diapo met `nvide := 0` : on utilise **`nvide := M`** (avec 0, aucun fournisseur ne pourrait déposer).
- Une version remet `num_v_atteint := 0` : on utilise **-1** (0 est un vrai type).
- `q` avait été oublié dans la mémoire partagée (correction du prof) : il y est.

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

## 4. Outils autorisés

- **System V uniquement** : `semget/semctl/semop`, `shmget/shmat/shmdt/shmctl`, `msgget/msgsnd/msgrcv/msgctl`.
- `pipe`, `fork`, `wait`, `exit`, `read`, `write`, `close`, `fopen/fscanf/fclose`, `rand/srand`, `sleep`, `malloc/free`, `perror`, `errno` (`ENOMSG`), `setvbuf`.
- **Interdit** : threads (`pthread`), IPC POSIX (`sem_open`, `sem_init`, `mq_open`, `shm_open`), `exec`, `ftok` (inutile), bibliothèques non vues en cours, astuces avancées.
- Compilation `gcc -Wall -Wextra` sans warning, sous Linux et WSL.

## 5. Organisation des fichiers

Un seul programme, plusieurs fichiers compilés ensemble. Les processus sont des fonctions appelées dans le fils après un `fork`.

| Fichier | Contenu | Responsable |
|---|---|---|
| `commun.h` | constantes, structures, sémaphores, prototypes (**le contrat**) | toute l'équipe |
| `ipc.c` | création/destruction des IPC, `P()`, `V()`, `Erreur()` | toute l'équipe |
| `main.c` | structure générale du prof | toute l'équipe |
| `magasinier.c` | processus Magasinier | H |
| `client.c` | processus Client | coéquipier 1 |
| `fournisseur.c` | processus Fournisseur | coéquipier 2 |
| `Fich`, `Makefile` | les 20 commandes de test, compilation | |

Les trois processus sont écrits. Toute modification d'un fichier commun (`commun.h`, `ipc.c`, `main.c`) se discute en équipe.

Les outils IPC sont créés dans `main` avec `IPC_PRIVATE` **avant** les `fork` : les identifiants sont des variables globales déjà prêtes dans chaque processus.

## 6. Le contrat : commun.h (contenu complet)

```c
/* commun.h : définitions communes aux trois processus */

#ifndef COMMUN_H
#define COMMUN_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>

/* Paramètres du sujet */
#define N  20   /* nombre de clients : une ligne de Fich par client.
                   Le Client lit Fich jusqu'au bout, N n'est donc pas testé */
#define M  3    /* taille du tampon Tv */
#define Nv 4    /* nombre de types de véhicules */
#define Np 5    /* nombre de pièces par véhicule */

/* Sémaphores. En C, nvide, mutex et mutexf du pseudo-code sont les numéros
   d'un même ensemble System V ; Tv, cpt et q sont les champs de *tampon */
#define NVIDE  0   /* cases vides de Tv (init M) */
#define MUTEX  1   /* protège cpt et cpt_tube */
#define MUTEXF 2   /* exclusion entre fournisseurs (Tv, q) */

/* ajout : le Client doit recevoir une réponse pour chaque commande, même refusée,
   sinon nb_cmd ne revient jamais à 0 */
#define REFUS (-1)     /* num_piece : commande refusée */

struct commande {
    int num_client;   /* 0..N-1 */
    int type_v;       /* 0..Nv-1, ou -1 : fin des commandes */
    int num_piece;    /* 0..Np-1, ou REFUS */
};

struct message {
    long mtype;              /* toujours 1 */
    struct commande cmd;
};

/* Mémoire partagée */
struct tampon {
    int Tv[M];   /* types des véhicules livrés */
    int cpt;     /* nombre de cases pleines */
    int q;       /* indice de dépôt */
    /* ajout : permet au Client de savoir s'il y a un résultat sans se bloquer sur read */
    int cpt_tube; /* résultats pas encore lus dans le tube, protégé par MUTEX */
};

extern int sem_id;
extern int qcmd_id;
extern int shm_id;
extern struct tampon *tampon;
extern int tube[2];

/* ipc.c */
void Erreur(const char *nom);   /* ajout : perror puis exit(1) */
void Creer_et_initialiser_semaphores(void);
void Creer_files_messages(void);
void Creer_et_attacher_tampon_et_cpt(void);
void Creer_tube(void);
void Detruire_semaphores(void);
void Detruire_file_messages(void);
void Detruire_tampon_et_cpt(void);
void Detruire_tube(void);
void P(int num_sem);
void V(int num_sem);

/* Processus */
void Client(void);
void Magasinier(void);
void Fournisseur(int i);

#endif
```

## 7. Règles d'échange

- **Qcmd** : `struct message` avec `mtype = 1` ; taille passée à `msgsnd`/`msgrcv` : `sizeof(struct commande)`.
- **Fin des commandes** : le Client envoie une seule fois `type_v = -1`.
- **Tube** : le Magasinier écrit un `struct commande` par réponse, **puis** augmente `cpt_tube` sous `MUTEX` (jamais avant). Le Client ne lit que si `cpt_tube > 0`.
- **Refus** : `num_piece = REFUS` (commande invalide ou jamais complétée).
- **Tv** : `tampon->Tv`, `tampon->cpt` (sous `MUTEX`), `tampon->q` (sous `MUTEXF`).
- **Affichage** : une ligne par événement, préfixée par le processus. `main` met `stdout` en mode ligne (`setvbuf`).

## 8. Ce que fait le Magasinier

- Reçoit sans bloquer (`msgrcv` avec `IPC_NOWAIT`), seule l'erreur `ENOMSG` est ignorée.
- `Tcmd[Nv]` : une liste chaînée par type, dans l'ordre d'arrivée, avec `Queue[Nv]` sur le dernier noeud. `Tverif[Nv][Np]` : commandes en attente par type et par pièce.
- Quand la ligne du type n'a plus de 0, `Verifier_vehicule` la décrémente et un Fournisseur est créé par `fork`.
- Teste `cpt` sous `MUTEX` ; prend `Tv[t]`, avance `t`, décrémente `cpt`, `V(NVIDE)`, puis `Satisfaire_requetes` : écrit les Np plus anciennes commandes (une par pièce), puis un seul `cpt_tube += Np`.
- S'arrête quand `fin_cmd_p` et `nb_cmd = 0` ; refuse les commandes restantes, ferme le tube, attend ses Fournisseurs.

## 9. Pièges à éviter

1. Ne jamais lire le tube sans `cpt_tube > 0` : un `read` bloquant donnerait un interblocage.
2. `write` d'abord, `cpt_tube++` ensuite.
3. Envoyer `type_v = -1` une seule fois, y compris quand la boucle sort avant l'envoi.
4. Fournisseur : `P(NVIDE)` **puis** `P(MUTEXF)` ; incrémenter `cpt` seulement après l'écriture dans Tv.
5. Pas de `printf` entre un `P` et son `V`.
6. `Client()` et `Fournisseur()` finissent par `exit(0)`.
7. `srand(getpid())` dans chaque processus qui tire au hasard.
8. Ne jamais recréer ni détruire les IPC hors de `main`.

### Limites connues

- Si une création d'IPC ou un `fork` échoue dans `main`, les outils déjà créés restent.
- Si le Client ou le Magasinier meurt sur une erreur, l'autre boucle sans fin.
- Tube plein et Qcmd pleine en même temps : interblocage théorique, impossible avec 20 commandes.
- Une ligne mal formée de `Fich` est considérée comme la fin du fichier.

## 10. Règles de style (exigées par l'équipe)

- C simple, propre, niveau étudiant sérieux. Pas de sur-ingénierie, pas d'astuces avancées. **Le code ne doit pas avoir l'air écrit par une IA.**
- Noms clairs, proches du prof (`nb_cmd`, `envoye_f`, `type_v`, `delai`…).
- Commentaires courts en français qui expliquent le **pourquoi**, surtout la synchronisation.
- Optimisation minimale mais réelle : pas de test ou calcul répété dans une boucle s'il peut être fait une fois avant (reproche reçu au TP précédent), pas d'attente inutile.
- Libérer les ressources : `fclose`, `close` des extrémités du tube, `free`.
- Vérifier les appels importants (`fopen`, `fork`…) avec `perror` puis `exit(1)`.

## 11. Compiler et tester

```
make          # compile avec -Wall -Wextra
./TP2         # Fich doit être dans le dossier courant
ipcs          # après l'exécution : aucune file, mémoire ni sémaphore
ps            # aucun processus TP2 restant
```

Résultats sur le code final (WSL Ubuntu, gcc 15) : aucun warning ; 10 exécutions normales avec 4 véhicules et 20 clients satisfaits ; `ipcs` vide et aucun processus restant. Cas limites (dernière ligne de `Fich` modifiée, timeout 30 s) : pièce 9 et type 7 : 15 satisfaits, 5 refusés ; type -1 : 15 satisfaits, 4 refusés, 1 ligne ignorée ; `Fich` vide ou absent : fin propre. AddressSanitizer et LeakSanitizer : aucun rapport (valgrind non installé).

Sur Ctrl+C, `main` détruit lui-même les IPC (traitant de SIGINT) et les autres processus meurent avec lui. Si le programme est tué autrement (`kill -9`), supprimer les IPC restants avec `ipcrm -q <id>`, `ipcrm -m <id>`, `ipcrm -s <id>`.
