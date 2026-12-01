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
