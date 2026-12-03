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
