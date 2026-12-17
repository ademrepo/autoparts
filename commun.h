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

#define N  20
#define M  3
#define Nv 4
#define Np 5

#define NVIDE  0
#define MUTEX  1
#define MUTEXF 2

struct commande {
    int num_client;
    int type_v;
    int num_piece;
};

struct message {
    long mtype;
    struct commande cmd;
};

struct tampon {
    int Tv[M];
    int cpt;
    int q;
    int cpt_tube;
};

extern int sem_id;
extern int qcmd_id;
extern int shm_id;
extern struct tampon *tampon;
extern int tube[2];

void Erreur(const char *nom);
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

void Client(void);
void Magasinier(void);
void Fournisseur(int i);

#endif
