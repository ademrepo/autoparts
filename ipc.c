/* ipc.c : création et destruction des outils de communication et de synchronisation */

#include "commun.h"

int sem_id;
int qcmd_id;
int shm_id;
struct tampon *tampon;
int tube[2];

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

void Erreur(const char *nom)
{
    perror(nom);
    exit(1);
}

void Creer_et_initialiser_semaphores(void)
{
    union semun arg;

    sem_id = semget(IPC_PRIVATE, 3, IPC_CREAT | 0600);
    if (sem_id == -1)
        Erreur("semget");
    arg.val = M;
    if (semctl(sem_id, NVIDE, SETVAL, arg) == -1)
        Erreur("semctl");
    arg.val = 1;
    if (semctl(sem_id, MUTEX, SETVAL, arg) == -1 || semctl(sem_id, MUTEXF, SETVAL, arg) == -1)
        Erreur("semctl");
}

void Creer_files_messages(void)
{
    qcmd_id = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (qcmd_id == -1)
        Erreur("msgget");
}

void Creer_et_attacher_tampon_et_cpt(void)
{
    shm_id = shmget(IPC_PRIVATE, sizeof(struct tampon), IPC_CREAT | 0600);
    if (shm_id == -1)
        Erreur("shmget");
    /* attaché avant les fork : les fils en héritent */
    tampon = (struct tampon *) shmat(shm_id, NULL, 0);
    if (tampon == (void *) -1)
        Erreur("shmat");
    tampon->cpt = 0;
    tampon->q = 0;
    tampon->cpt_tube = 0;   /* ajout : aucun résultat dans le tube au départ */
}

void Creer_tube(void)
{
    if (pipe(tube) == -1)
        Erreur("pipe");
}

void Detruire_semaphores(void)
{
    /* perror sans exit : il faut encore détruire les autres outils */
    if (semctl(sem_id, 0, IPC_RMID) == -1)
        perror("semctl IPC_RMID");
}

void Detruire_file_messages(void)
{
    if (msgctl(qcmd_id, IPC_RMID, NULL) == -1)
        perror("msgctl IPC_RMID");
}

void Detruire_tampon_et_cpt(void)
{
    shmdt(tampon);
    if (shmctl(shm_id, IPC_RMID, NULL) == -1)
        perror("shmctl IPC_RMID");
}

void Detruire_tube(void)
{
    close(tube[0]);
    close(tube[1]);
}

void P(int num_sem)
{
    struct sembuf op = {num_sem, -1, 0};

    if (semop(sem_id, &op, 1) == -1)
        Erreur("semop P");
}

void V(int num_sem)
{
    struct sembuf op = {num_sem, 1, 0};

    if (semop(sem_id, &op, 1) == -1)
        Erreur("semop V");
}
