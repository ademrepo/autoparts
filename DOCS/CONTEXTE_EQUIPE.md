# TP2 Systèmes d'exploitation : contexte commun pour l'équipe

Ce document rassemble tout ce qu'on sait du projet (sujet, diapos du prof, choix faits ensemble) pour que nos trois processus restent compatibles. Si quelque chose ici vous semble faux ou contredit le cours, on en parle avant de modifier quoi que ce soit.

## 1. Le sujet en bref

Gestion de la vente de pièces détachées autos d'occasion (USTHB, M1 IV, échéance le 08/12/2026).

- **Client** (un seul processus qui représente N clients) : lit les commandes dans le fichier `Fich` (une par client), les envoie au Magasinier dans la file de messages **Qcmd**, puis reçoit les pièces dans le **Tube** et déclare chaque client satisfait.
- **Magasinier** (le commerçant) : n'a aucune pièce en stock. Il enregistre localement les commandes. Dès que les commandes reçues pour un type de véhicule couvrent toutes ses pièces, il crée un processus **Fournisseur** pour commander un véhicule entier de ce type. Quand le véhicule arrive dans le tampon **Tv**, il le démonte et envoie les pièces aux clients concernés dans le Tube, dans l'ordre d'arrivée des commandes.
- **Fournisseur(i)** (créé par le Magasinier, un par véhicule commandé) : après quelques tentatives, dépose le véhicule de type i dans le tampon Tv puis se termine.

### Architecture (diagramme du prof)

```
Fich --> Client --(Qcmd)--> Magasinier --(Tube)--> Client
                                ^
                                | Tv (tampon partagé de taille M)
              Fournisseur 1, Fournisseur 2, ..., Fournisseur i
```

### Paramètres

| Nom | Valeur | Sens |
|---|---|---|
| N | 20 | nombre de clients |
| M | 3 | taille du tampon Tv |
| Nv | 4 | nombre de types de véhicules |
| Np | 5 | nombre de pièces par véhicule |

Le code doit marcher pour n'importe quelles valeurs : on utilise toujours les constantes, jamais 20, 3, 4 ou 5 écrits en dur.

### Texte du sujet (TP2_2627)

> **Gestion de la vente de pièces détachées autos d'occasion.** Chaque client désirant une pièce donnée pour un véhicule d'un certain type envoie sa commande au commerçant. Le commerçant ne dispose d'aucune pièce. Il commande un véhicule entier d'un certain type à un fournisseur dès qu'il reçoit la commande de chacune de ses pièces (Np pièces par type). En recevant ce véhicule, il le dissocie en pièces pour servir les requêtes.
>
> - **Client** : processus cyclique qui représente N clients. Il envoie de temps à autre la commande du prochain client dans la file de messages **Qcmd** (les requêtes sont dans le fichier **Fich**, une par client). En recevant chaque pièce, il déclare la requête satisfaite.
> - **Magasinier** : récolte localement les commandes. Dès qu'elles forment un véhicule d'un type (parmi Nv), il crée un **Fournisseur**. En recevant le véhicule, il le dissocie et sert les requêtes **dans l'ordre d'arrivée**, résultats envoyés dans un **tube**.
> - **Fournisseur** : après quelques tentatives, dépose le véhicule dans un tampon **Tv** de taille M et se termine.
>
> Travail demandé : synchroniser tous les processus avec des **sémaphores**, avec une interface textuelle (impressions) pour suivre le fonctionnement. **N = 20 ; M = 3 ; Nv = 4 ; Np = 5.** Notions : création de processus, mémoire partagée, sémaphores, files de messages, tubes anonymes.

## 2. Structures (diapos du prof)

- **Qcmd** et **Tube** : `(num_client, type_v, num_piece)`.
- **Tv** : `(type_v)`.
- `num_client` ∈ [0..N-1], `type_v` ∈ [0..Nv-1], `num_piece` ∈ [0..Np-1].
- Variables partagées : `cpt` (nombre de cases pleines de Tv, protégé par `mutex`) et `q` (indice de dépôt des fournisseurs, protégé par `mutexf`).
- `t` (indice de retrait dans Tv) est local au Magasinier, car lui seul retire.

### Sémaphores

| Sémaphore | Valeur initiale | Rôle |
|---|---|---|
| `nvide` | M | nombre de cases vides de Tv pour les fournisseurs |
| `mutex` | 1 | accès exclusif à `cpt` et `cpt_tube` |
| `mutexf` | 1 | accès exclusif des fournisseurs à Tv et `q` |

Il n'y a pas de sémaphore « plein » : le Magasinier ne doit jamais se bloquer sur Tv, il teste `cpt` sous `mutex`.

### Fichier Fich (données de test du cours)

Une ligne par client, au format `num_client type_v num_piece` :

```
(0,0,0) (1,0,1) (2,0,2) (3,1,0) (4,2,1)
(5,0,3) (6,0,4) (7,1,1) (8,1,2) (9,1,3)
(10,2,0) (11,1,4) (12,2,2) (13,2,3) (14,3,0)
(15,2,4) (16,3,1) (17,3,2) (18,3,3) (19,3,4)
```

Le fichier `Fich` du dossier contient exactement ces 20 lignes. Résultat attendu : 4 véhicules commandés (un par type) et les 20 clients satisfaits.

## 3. Pseudo-code du prof

### Client

```
mess: (num_client, type_v, num_piece);
entier nb_cmd := 0;    // commandes envoyées et pas encore satisfaites
entier envoye_f := 0;
Debut
Ouvrir(Fich);
Tantque non fin(Fich) ou (nb_cmd <> 0) Faire
    Si non fin(Fich) Alors
        Si Agenerer() Alors       // Agenerer() renvoie un booléen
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
semaphore mutexf := 1;
entier q := 0;   // indice de dépôt, commun à tous les fournisseurs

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
    Si recu(Qcmd, mess) Alors
      Si mess.type_v <> -1 Alors
        Enregistrer_cmd(mess); num_v_atteint := Verifier_vehicule();
        Si num_v_atteint <> -1 Alors
          Créer(Fournisseur(mess.type_v)); nb_cmd := nb_cmd+1; num_v_atteint := -1
        Fsi
      Sinon fin_cmd_p := vrai
  P(mutex);
  Si cpt <> 0 Alors V(mutex); type_v := Tv[t]; t := (t+1) mod M;
                    P(mutex); cpt := cpt-1; V(mutex); V(nvide);
                    nb_cmd := nb_cmd-1; Satisfaire_requetes(type_v)
  Sinon V(mutex)
Jusqu'à (fin_cmd_p et nb_cmd = 0)
```

### Structure générale (main)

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

## 4. Incohérences des diapos et ce qu'on a retenu

| Diapo | Ce qu'on a retenu | Pourquoi |
|---|---|---|
| Une diapo met `nvide := 0` | `nvide := M` | avec 0, aucun fournisseur ne pourrait déposer ; la dernière diapo dit M |
| Une version remet `num_v_atteint := 0` | remis à `-1` | 0 est un vrai type de véhicule, -1 veut dire « aucun » |
| `q` oublié dans la mémoire partagée | `q` est dans le tampon partagé avec Tv et cpt | correction donnée par le prof |

## 5. Choix techniques communs

- **Outils : System V uniquement** : `semget/semctl/semop`, `shmget/shmat/shmdt/shmctl`, `msgget/msgsnd/msgrcv/msgctl`, plus `pipe`, `fork`, `wait`, `exit`, `malloc/free`. Pas de threads, pas d'IPC POSIX, pas d'`exec`.
- **Un seul programme** en plusieurs fichiers. Les processus sont des fonctions lancées après un `fork`.
- Les outils IPC sont créés avec `IPC_PRIVATE` dans `main`, **avant** les `fork`.

### Répartition des fichiers

| Fichier | Contenu | Responsable |
|---|---|---|
| `commun.h` | constantes, structures, sémaphores, prototypes (**le contrat**) | toute l'équipe |
| `ipc.c` | création/destruction des IPC, `P()`, `V()`, `Erreur()` | toute l'équipe |
| `main.c` | structure générale du prof | toute l'équipe |
| `magasinier.c` | processus Magasinier | H |
| `client.c` | processus Client | coéquipier 1 |
| `fournisseur.c` | processus Fournisseur | coéquipier 2 |
| `Fich`, `Makefile` | les 20 commandes de test, compilation | |

### Le contrat : commun.h

**Ne modifiez pas `commun.h` seul.**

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

### Règles d'échange

- **Qcmd** : `struct message` avec `mtype = 1` ; taille passée à `msgsnd`/`msgrcv` : `sizeof(struct commande)`.
- **Fin des commandes** : le Client envoie une seule fois `type_v = -1`.
- **Tube** : le Magasinier écrit un `struct commande` par réponse, **puis** augmente `cpt_tube` sous `MUTEX` (jamais avant). Le Client ne lit que si `cpt_tube > 0`.
- **Refus** : `num_piece = REFUS` (commande invalide ou jamais complétée).
- **Tv** : `tampon->Tv`, `tampon->cpt` (sous `MUTEX`), `tampon->q` (sous `MUTEXF`).
- **Affichage** : une ligne par événement, préfixée par le processus. `main` met `stdout` en mode ligne (`setvbuf`).

### Extrémités du tube

| Processus | Ferme |
|---|---|
| main | `tube[0]` et `tube[1]` juste après les deux `fork` |
| Client | `tube[1]` au début, `tube[0]` à la fin |
| Magasinier | `tube[0]` au début, `tube[1]` à la fin |
| Fournisseur | `tube[1]` (fait par le Magasinier dans le fils) |

## 6. Écarts avec le pseudo-code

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

## 7. Le Magasinier et les blocages

- Reçoit sans bloquer (`msgrcv` avec `IPC_NOWAIT`), seule l'erreur `ENOMSG` est ignorée.
- `Tcmd[Nv]` : une liste chaînée par type, dans l'ordre d'arrivée, avec `Queue[Nv]` sur le dernier noeud. `Tverif[Nv][Np]` : commandes en attente par type et par pièce.
- Quand la ligne du type n'a plus de 0, `Verifier_vehicule` la décrémente et un Fournisseur est créé par `fork`.
- Teste `cpt` sous `MUTEX` ; prend `Tv[t]`, avance `t`, décrémente `cpt`, `V(NVIDE)`, puis `Satisfaire_requetes` : écrit les Np plus anciennes commandes (une par pièce), puis un seul `cpt_tube += Np`.
- S'arrête quand `fin_cmd_p` et `nb_cmd = 0` ; refuse les commandes restantes, ferme le tube, attend ses Fournisseurs.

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

### Limites connues

- Si une création d'IPC ou un `fork` échoue dans `main`, les outils déjà créés restent.
- Si le Client ou le Magasinier meurt sur une erreur, l'autre boucle sans fin.
- Tube plein et Qcmd pleine en même temps : interblocage théorique, impossible avec 20 commandes.
- Une ligne mal formée de `Fich` est considérée comme la fin du fichier.

## 8. Compiler et tester

```
make          # compile avec -Wall -Wextra
./TP2         # Fich doit être dans le dossier courant
ipcs          # après l'exécution : aucune file, mémoire ni sémaphore
ps            # aucun processus TP2 restant
```

Résultats sur le code final (WSL Ubuntu, gcc 15) : aucun warning ; 10 exécutions normales avec 4 véhicules et 20 clients satisfaits ; `ipcs` vide et aucun processus restant. Cas limites (dernière ligne de `Fich` modifiée, timeout 30 s) : pièce 9 et type 7 : 15 satisfaits, 5 refusés ; type -1 : 15 satisfaits, 4 refusés, 1 ligne ignorée ; `Fich` vide ou absent : fin propre. AddressSanitizer et LeakSanitizer : aucun rapport (valgrind non installé).

Sur Ctrl+C, `main` détruit lui-même les IPC (traitant de SIGINT) et les autres processus meurent avec lui. Si le programme est tué autrement (`kill -9`), supprimer les IPC restants avec `ipcrm -q <id>`, `ipcrm -m <id>`, `ipcrm -s <id>`.

## 9. Règles de style (pour que le rendu soit cohérent)

- C simple et lisible, niveau étudiant : pas d'astuces avancées, pas de bibliothèques qu'on n'a pas vues en cours.
- Noms de variables clairs, proches de ceux du prof (`nb_cmd`, `envoye_f`, `type_v`…).
- Commentaires courts en français, qui expliquent le **pourquoi**, surtout pour la synchronisation.
- Pas de test ni de calcul répété dans une boucle s'il peut être fait une seule fois avant (reproche reçu au TP précédent).
- Libérer les ressources : fermer les fichiers et les extrémités du tube, `free` ce qui a été alloué.
- Vérifier le retour des appels importants (`fopen`, `fork`…) avec `perror` puis `exit(1)`.
