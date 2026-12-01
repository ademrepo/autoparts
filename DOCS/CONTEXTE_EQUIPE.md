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
| `mutex` | 1 | accès exclusif à `cpt` |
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

### Magasinier (pour information, déjà écrit dans `magasinier.c`)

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

- **Outils : System V uniquement** : `semget/semctl/semop`, `shmget/shmat/shmdt/shmctl`, `msgget/msgsnd/msgrcv/msgctl`, plus `pipe`, `fork`, `wait`, `exit`, et `malloc/free`. Pas de threads, pas d'IPC POSIX (`sem_open`, `mq_open`…), pas d'`exec`.
- **Un seul programme** en plusieurs fichiers compilés ensemble. Les processus sont des fonctions lancées après un `fork`.
- Les outils IPC sont créés avec `IPC_PRIVATE` dans `main`, **avant** les `fork` : tous les processus héritent des identifiants, pas besoin de `ftok`.
- Compilation avec `gcc` simple, doit marcher sous Linux et WSL.

### Répartition des fichiers

| Fichier | Contenu | Responsable |
|---|---|---|
| `commun.h` | constantes, structures, sémaphores, prototypes (**le contrat**) | toute l'équipe |
| `ipc.c` | création/destruction des IPC, fonctions `P()` et `V()` | toute l'équipe |
| `main.c` | structure générale du prof | toute l'équipe |
| `magasinier.c` | processus Magasinier | H |
| `client.c` | processus Client | coéquipier 1 |
| `fournisseur.c` | processus Fournisseur | coéquipier 2 |
| `Fich` | les 20 commandes de test | |
| `Makefile` | compilation | |

`client.c` et `fournisseur.c` existent déjà dans le dossier, mais ce sont **des versions de test** écrites seulement pour vérifier le Magasinier. Remplacez-les par vos versions (vous pouvez vous en inspirer).

### Le contrat : commun.h

**Ne modifiez pas `commun.h` seul.** Si vous avez besoin d'un changement, prévenez les deux autres, car tout le monde en dépend.

Ce qu'il définit :

```c
#define N  20
#define M  3
#define Nv 4
#define Np 5

#define NVIDE  0   /* numéros des sémaphores dans l'ensemble sem_id */
#define MUTEX  1
#define MUTEXF 2

struct commande { int num_client; int type_v; int num_piece; };
struct message  { long mtype; struct commande cmd; };   /* message de Qcmd */
struct tampon   { int Tv[M]; int cpt; int q; };         /* mémoire partagée */

extern int sem_id, qcmd_id, shm_id;
extern struct tampon *tampon;   /* déjà attaché, utilisable directement */
extern int tube[2];

void P(int num_sem);
void V(int num_sem);

void Client(void);
void Magasinier(void);
void Fournisseur(int i);
```

### Règles d'échange à respecter

- **Qcmd** : `mess.mtype = 1` toujours. Envoi avec `msgsnd(qcmd_id, &mess, sizeof(struct commande), 0)`. La taille donnée est celle de la commande, **sans** le `mtype`.
- **Fin des commandes** : le Client envoie un dernier message avec `type_v = -1`.
- **Tube** : le Magasinier écrit un `struct commande` par pièce dans `tube[1]`. Le Client lit avec `read(tube[0], &cmd, sizeof(struct commande))`. Quand le Magasinier a fini, il ferme le tube et `read` renvoie 0.
- **Tv** : on y accède par `tampon->Tv[...]`, `tampon->cpt`, `tampon->q`.
- **Sémaphores** : uniquement avec `P(NVIDE)`, `V(MUTEX)`, etc.

### Extrémités du tube à fermer

Un processus qui garde ouverte une extrémité qu'il n'utilise pas peut empêcher les autres de voir la fin du tube.

| Processus | Ferme | Garde |
|---|---|---|
| main (père) | `tube[0]` et `tube[1]` juste après les deux `fork` | rien |
| Client | `tube[1]` au début | `tube[0]`, fermé à la fin |
| Magasinier | `tube[0]` au début | `tube[1]`, fermé à la fin |
| Fournisseur | `tube[1]` (déjà fait par le Magasinier dans le fils, avant d'appeler `Fournisseur`) | rien |

### Fin des processus

- `Client()` et `Fournisseur(i)` doivent se terminer par **`exit(0)`**, sinon le fils reviendrait dans `main` et referait les `fork`.
- Le Magasinier attend lui-même ses Fournisseurs (`wait`) pour ne pas laisser de zombies. Le Fournisseur n'a rien à faire de spécial pour ça.
- `main` attend le Client et le Magasinier, puis détruit tous les outils IPC.

### Affichage

Une ligne par événement, préfixée par le nom du processus :

```
[Client] commande envoyée : client 3, type 1, pièce 0
[Magasinier] commande reçue : client 3, type 1, pièce 0
[Fournisseur 1234] véhicule de type 1 déposé dans Tv
[Client] client 3 satisfait : type 1, pièce 0
```

`main` désactive le tampon de `stdout` (`setbuf(stdout, NULL)`), donc pas besoin de `fflush`.

## 6. Ce que chacun doit écrire

### Client — `void Client(void)` dans `client.c`

1. Fermer `tube[1]`, ouvrir `Fich`.
2. Suivre le pseudo-code du prof : envoyer les commandes dans Qcmd (`mtype = 1`), compter `nb_cmd`, envoyer `type_v = -1` une seule fois à la fin du fichier, lire les pièces dans le tube et afficher chaque client satisfait.
3. Fermer `Fich` et `tube[0]`, puis `exit(0)`.

**Point à vérifier avec le prof** : dans le pseudo-code, « Si recu(Tube, mess) » est dans la même boucle que les envois. Si ce `read` est bloquant, le Client peut rester bloqué à attendre une pièce alors que le Magasinier attend justement les commandes suivantes pour compléter un véhicule : **interblocage**. Deux solutions possibles :
- rendre la lecture non bloquante (`fcntl(tube[0], F_SETFL, O_NONBLOCK)`, puis `read` renvoie -1 s'il n'y a rien) ; à vérifier si `fcntl` est autorisé ;
- ou, comme la version de test, envoyer d'abord toutes les commandes puis lire les `nb_cmd` résultats (lecture bloquante, sans risque).

Autre conseil : arrêter aussi la boucle si `read` renvoie 0 (tube fermé), sinon le Client attendrait à l'infini des commandes qui ne compléteront jamais un véhicule.

### Fournisseur — `void Fournisseur(int i)` dans `fournisseur.c`

1. `srand(getpid())` pour que chaque fournisseur ait son propre hasard.
2. Boucle d'attente « Tant que non Agenerer() faire attendre(delai) » (par exemple `rand() % 2` et `sleep(1)`).
3. `P(NVIDE); P(MUTEXF); tampon->Tv[tampon->q] = i; tampon->q = (tampon->q + 1) % M; V(MUTEXF); P(MUTEX); tampon->cpt++; V(MUTEX);`
4. Afficher le dépôt, puis `exit(0)`.

Il n'est pas créé par `main` mais par le Magasinier (un `fork` par véhicule).

## 7. Ce que fait déjà le Magasinier (magasinier.c)

- Reçoit les commandes sans se bloquer (`msgrcv` avec `IPC_NOWAIT`).
- `Tcmd[Nv]` : une liste chaînée par type, commandes dans l'ordre d'arrivée. `Tverif[Nv][Np]` : nombre de commandes en attente par type et par pièce.
- Quand une ligne de `Tverif` n'a plus de 0, il décrémente la ligne et crée un Fournisseur pour ce type.
- Teste `cpt` sous `MUTEX`. S'il y a un véhicule, il le retire de `Tv[t]`, fait `V(NVIDE)`, puis envoie dans le tube la plus ancienne commande de chaque pièce.
- S'arrête quand le Client a envoyé `-1` et que tous les véhicules commandés sont reçus.
- Deux ajouts au pseudo-code :
  - une commande avec un type ou une pièce hors limites est affichée puis ignorée ;
  - à la fin, les commandes qui n'ont jamais complété un véhicule sont affichées « non satisfaites » puis libérées.

## 8. Compiler et tester

```
make          # ou : gcc -Wall -o TP2 main.c ipc.c client.c magasinier.c fournisseur.c
./TP2         # Fich doit être dans le dossier courant
ipcs          # après l'exécution : aucune file, mémoire ni sémaphore ne doit rester
```

Si le programme est interrompu (Ctrl+C), des IPC peuvent rester : les supprimer avec `ipcrm -q <id>`, `ipcrm -m <id>`, `ipcrm -s <id>`.

Vérifications : compilation sans avertissement avec `-Wall`, 4 véhicules, 20 clients satisfaits, le programme se termine seul, `ipcs` vide, aucun processus `TP2` restant (`ps`).

## 9. Règles de style (pour que le rendu soit cohérent)

- C simple et lisible, niveau étudiant : pas d'astuces avancées, pas de bibliothèques qu'on n'a pas vues en cours.
- Noms de variables clairs, proches de ceux du prof (`nb_cmd`, `envoye_f`, `type_v`…).
- Commentaires courts en français, qui expliquent le **pourquoi**, surtout pour la synchronisation.
- Pas de test ni de calcul répété dans une boucle s'il peut être fait une seule fois avant (reproche reçu au TP précédent).
- Libérer les ressources : fermer les fichiers et les extrémités du tube, `free` ce qui a été alloué.
- Vérifier le retour des appels importants (`fopen`, `fork`…) avec `perror` puis `exit(1)`.
