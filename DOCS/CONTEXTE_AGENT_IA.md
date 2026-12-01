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
| `MUTEX` | 1 | accès exclusif à `cpt` (Magasinier et Fournisseurs) |
| `MUTEXF` | 1 | accès exclusif des Fournisseurs à `Tv` et `q` |

Mémoire partagée : `Tv[M]`, `cpt` (nombre de cases pleines), `q` (indice de dépôt des fournisseurs). `t` (indice de retrait) est local au Magasinier. **Pas de sémaphore « plein »** : le Magasinier ne se bloque jamais sur Tv, il teste `cpt` sous `MUTEX`.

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

### Magasinier (déjà écrit, pour information)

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

### Incohérences des diapos déjà tranchées

- Une diapo met `nvide := 0` : on utilise **`nvide := M`** (avec 0, aucun fournisseur ne pourrait déposer).
- Une version remet `num_v_atteint := 0` : on utilise **-1** (0 est un vrai type).
- `q` avait été oublié dans la mémoire partagée (correction du prof) : il y est.

## 4. Outils autorisés

- **System V uniquement** : `semget/semctl/semop`, `shmget/shmat/shmdt/shmctl`, `msgget/msgsnd/msgrcv/msgctl`.
- `pipe`, `fork`, `wait`, `exit`, `read`, `write`, `close`, `fopen/fscanf/fclose`, `rand/srand`, `sleep`, `malloc/free`.
- **Interdit** : threads (`pthread`), IPC POSIX (`sem_open`, `sem_init`, `mq_open`, `shm_open`), `exec`, `ftok` (inutile), bibliothèques non vues en cours, astuces avancées.
- Compilation `gcc -Wall`, doit marcher sous Linux et WSL.

## 5. Organisation des fichiers

Un seul programme, plusieurs fichiers compilés ensemble. Les processus sont des fonctions appelées dans le fils après un `fork`.

| Fichier | Contenu | Qui le modifie |
|---|---|---|
| `commun.h` | le contrat (ci-dessous) | **ne pas modifier** sans accord de l'équipe |
| `ipc.c` | création/destruction des IPC, `P()` et `V()` | **ne pas modifier** |
| `main.c` | crée les IPC, `fork` Client, `fork` Magasinier, ferme le tube, 2 × `wait`, détruit les IPC | **ne pas modifier** |
| `magasinier.c` | processus Magasinier (fait par H) | **ne pas modifier** |
| `client.c` | `void Client(void)` | coéquipier « Client » |
| `fournisseur.c` | `void Fournisseur(int i)` | coéquipier « Fournisseur » |
| `Fich`, `Makefile` | données de test, compilation | |

**Tu ne modifies que `client.c` ou `fournisseur.c`** (celui de ton utilisateur). Les versions présentes au départ sont des versions de test écrites pour vérifier le Magasinier : elles fonctionnent et peuvent servir de base, mais ton utilisateur doit écrire la sienne en suivant le pseudo-code du prof.

Les outils IPC sont créés dans `main` avec `IPC_PRIVATE` **avant** les `fork` : les identifiants (`sem_id`, `qcmd_id`, `tampon`, `tube`) sont des variables globales déjà prêtes dans chaque processus. Il ne faut ni recréer ni rattacher quoi que ce soit.

## 6. Le contrat : commun.h (contenu complet)

```c
/* commun.h : interface commune aux trois processus (Client, Magasinier, Fournisseur).
   Les trois membres de l'équipe doivent utiliser exactement ces définitions. */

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
#define N  20   /* nombre de clients */
#define M  3    /* taille du tampon Tv */
#define Nv 4    /* nombre de types de véhicules */
#define Np 5    /* nombre de pièces par véhicule */

/* Numéros des sémaphores dans l'ensemble créé par semget */
#define NVIDE  0   /* cases vides de Tv, initialisé à M */
#define MUTEX  1   /* accès exclusif à cpt, initialisé à 1 */
#define MUTEXF 2   /* accès exclusif des fournisseurs à Tv et q, initialisé à 1 */

/* Commande d'une pièce : utilisée dans Qcmd et dans le tube */
struct commande {
    int num_client;   /* 0..N-1 */
    int type_v;       /* 0..Nv-1, ou -1 pour dire "fin des commandes" */
    int num_piece;    /* 0..Np-1 */
};

/* Message de la file Qcmd (msgsnd/msgrcv exigent un long au début) */
struct message {
    long mtype;              /* toujours 1 */
    struct commande cmd;
};

/* Contenu de la mémoire partagée */
struct tampon {
    int Tv[M];   /* types des véhicules livrés */
    int cpt;     /* nombre de cases pleines, protégé par MUTEX */
    int q;       /* indice de dépôt des fournisseurs, protégé par MUTEXF */
};

/* Identifiants des outils IPC, créés dans main avant les fork */
extern int sem_id;
extern int qcmd_id;
extern int shm_id;
extern struct tampon *tampon;
extern int tube[2];

/* ipc.c */
void Creer_et_initialiser_semaphores(void);
void Creer_file_messages(void);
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

Fonctions déjà fournies par `ipc.c` : `P(NVIDE)`, `V(MUTEX)`, etc. (un `semop` de -1 ou +1 sur le sémaphore indiqué).

## 7. Règles d'échange

- **Qcmd** : `struct message mess; mess.mtype = 1;` puis `msgsnd(qcmd_id, &mess, sizeof(struct commande), 0)`. La taille donnée est celle de la commande, **sans** le `long mtype`. Le Magasinier lit avec `msgrcv(..., 1, IPC_NOWAIT)`.
- **Fin des commandes** : le Client envoie **une seule fois** un message avec `type_v = -1`, après la dernière commande.
- **Tube** : le Magasinier écrit un `struct commande` par pièce dans `tube[1]`. Le Client lit `read(tube[0], &cmd, sizeof(struct commande))`. Quand le Magasinier se termine, il ferme `tube[1]` et `read` renvoie 0.
- **Tv** : `tampon->Tv[...]`, `tampon->cpt`, `tampon->q`.
- **Affichage** : une ligne par événement, préfixée par le processus. `main` fait `setbuf(stdout, NULL)`, pas besoin de `fflush`.

```
[Client] commande envoyée : client 3, type 1, pièce 0
[Client] client 3 satisfait : type 1, pièce 0
[Fournisseur 1234] véhicule de type 1 déposé dans Tv
```

## 8. Ce que fait le Magasinier (pour comprendre ce qu'il attend de toi)

- Structures locales : `Tcmd[Nv]` (une liste chaînée par type, commandes dans l'ordre d'arrivée, avec un pointeur `Queue[Nv]` sur le dernier noeud pour ajouter sans parcourir) et `Tverif[Nv][Np]` (nombre de commandes en attente par type et par pièce).
- À chaque commande : ajout dans `Tcmd`, `Tverif[type][piece]++`, puis vérification de la ligne `type` seulement. Si aucune case n'est à 0 : la ligne est décrémentée et un Fournisseur est créé par `fork` pour ce type.
- Dans le fils, le Magasinier ferme `tube[1]`, appelle `Fournisseur(type)`, puis fait un `exit(0)` **de sécurité**. Ce `exit(0)` ne remplace pas celui du Fournisseur : `Fournisseur()` doit quand même se terminer elle-même par `exit(0)`.
- Il teste `cpt` sous `MUTEX` ; s'il y a un véhicule, il le prend dans `Tv[t]`, fait `cpt--` sous `MUTEX`, `V(NVIDE)`, puis envoie dans le tube, pour chaque pièce, la commande la plus ancienne.
- Il s'arrête quand il a reçu `type_v = -1` et que tous les véhicules commandés sont arrivés, attend ses Fournisseurs (`wait`, pas de zombies), signale les commandes jamais complétées, ferme `tube[1]` et fait `exit(0)`.
- Une commande avec un type ou une pièce hors limites est affichée puis ignorée.

## 9. Pièges à éviter

1. **Interblocage sur le tube (Client).** Dans le pseudo-code, « Si recu(Tube, mess) » est dans la même boucle que les envois. Un `read` bloquant à cet endroit peut bloquer le Client en attente d'une pièce alors que le Magasinier attend les commandes suivantes pour compléter un véhicule. Solutions : lecture non bloquante (`fcntl(tube[0], F_SETFL, O_NONBLOCK)`, puis `read` renvoie -1 s'il n'y a rien ; **demander à l'utilisateur si `fcntl` est autorisé**), ou bien envoyer toutes les commandes puis `-1`, et seulement ensuite lire les `nb_cmd` résultats en bloquant (c'est ce que fait la version de test).
2. Arrêter aussi la lecture si `read` renvoie 0 (tube fermé), sinon le Client attend à l'infini des commandes qui ne compléteront jamais un véhicule.
3. Envoyer `type_v = -1` **une seule fois**.
4. **Fermer les extrémités du tube** : le Client ferme `tube[1]` dès le début et `tube[0]` à la fin. Le Fournisseur n'a rien à fermer (le Magasinier l'a déjà fait dans le fils).
5. `Client()` et `Fournisseur()` se terminent par **`exit(0)`**, sinon le fils continuerait dans le code de son père.
6. `mtype = 1` (jamais 0) et `sizeof(struct commande)` pour `msgsnd`/`read`.
7. Ordre dans le Fournisseur : **`P(NVIDE)` puis `P(MUTEXF)`**, dépôt dans `Tv[q]`, `q = (q + 1) % M`, `V(MUTEXF)`, puis `P(MUTEX); cpt++; V(MUTEX)`. Faire `P(MUTEXF)` avant `P(NVIDE)` bloquerait les autres fournisseurs pendant qu'on attend une case. Incrémenter `cpt` seulement **après** l'écriture dans Tv, sinon le Magasinier pourrait lire une case pas encore remplie.
8. `srand(getpid())` au début du Fournisseur, sinon tous les fournisseurs (créés par `fork`) ont le même hasard.
9. Ne jamais détruire ou recréer les IPC dans Client ou Fournisseur : c'est le rôle de `main`.

## 10. Règles de style (exigées par l'équipe)

- C simple, propre, niveau étudiant sérieux. Pas de sur-ingénierie, pas d'astuces avancées. **Le code ne doit pas avoir l'air écrit par une IA.**
- Noms clairs, proches du prof (`nb_cmd`, `envoye_f`, `type_v`, `delai`…).
- Commentaires courts en français qui expliquent le **pourquoi**, surtout la synchronisation.
- Optimisation minimale mais réelle : pas de test ou calcul répété dans une boucle s'il peut être fait une fois avant (reproche reçu au TP précédent), pas d'attente inutile.
- Libérer les ressources : `fclose`, `close` des extrémités du tube, `free`.
- Vérifier les appels importants (`fopen`, `fork`…) avec `perror` puis `exit(1)`.

## 11. Compiler et tester

```
make          # ou : gcc -Wall -o TP2 main.c ipc.c client.c magasinier.c fournisseur.c
./TP2         # Fich doit être dans le dossier courant
ipcs          # après l'exécution : aucune file, mémoire ni sémaphore ne doit rester
ps            # aucun processus TP2 ne doit rester
```

Si le programme est interrompu (Ctrl+C), supprimer les IPC restants avec `ipcrm -q <id>`, `ipcrm -m <id>`, `ipcrm -s <id>`.

Critères de réussite : compilation sans avertissement avec `-Wall`, 4 véhicules, 20 clients satisfaits, le programme se termine seul, `ipcs` vide, aucun processus restant. Teste aussi plusieurs exécutions (le hasard change l'ordre des événements).
