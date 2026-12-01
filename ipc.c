/* ipc.c : création et destruction des outils de communication et de synchronisation */

#include "commun.h"

int sem_id;
int qcmd_id;
int shm_id;
struct tampon *tampon;
int tube[2];

/* Sous Linux, l'union semun doit être déclarée par le programme */
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

void Creer_et_initialiser_semaphores(void)
{
    union semun arg;

    /* IPC_PRIVATE suffit : tous les processus sont créés par fork et héritent de sem_id */
    sem_id = semget(IPC_PRIVATE, 3, IPC_CREAT | 0600);
    if (sem_id == -1) {
        perror("semget");
        exit(1);
    }
    arg.val = M;
    semctl(sem_id, NVIDE, SETVAL, arg);   /* au départ les M cases sont vides */
    arg.val = 1;
    semctl(sem_id, MUTEX, SETVAL, arg);
    semctl(sem_id, MUTEXF, SETVAL, arg);
}

void Creer_file_messages(void)
{
    qcmd_id = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (qcmd_id == -1) {
        perror("msgget");
        exit(1);
    }
}

void Creer_et_attacher_tampon_et_cpt(void)
{
    shm_id = shmget(IPC_PRIVATE, sizeof(struct tampon), IPC_CREAT | 0600);
    if (shm_id == -1) {
        perror("shmget");
        exit(1);
    }
    /* Attaché avant les fork : les fils héritent de l'attachement */
    tampon = (struct tampon *) shmat(shm_id, NULL, 0);
    if (tampon == (void *) -1) {
        perror("shmat");
        exit(1);
    }
    tampon->cpt = 0;
    tampon->q = 0;
}

void Creer_tube(void)
{
    if (pipe(tube) == -1) {
        perror("pipe");
        exit(1);
    }
}

void Detruire_semaphores(void)
{
    semctl(sem_id, 0, IPC_RMID);
}

void Detruire_file_messages(void)
{
    msgctl(qcmd_id, IPC_RMID, NULL);
}

void Detruire_tampon_et_cpt(void)
{
    shmdt(tampon);
    shmctl(shm_id, IPC_RMID, NULL);
}

void Detruire_tube(void)
{
    close(tube[0]);
    close(tube[1]);
}

/* P et V : opérations classiques sur un sémaphore de l'ensemble */
void P(int num_sem)
{
    struct sembuf op = {num_sem, -1, 0};
    semop(sem_id, &op, 1);
}

void V(int num_sem)
{
    struct sembuf op = {num_sem, 1, 0};
    semop(sem_id, &op, 1);
}
