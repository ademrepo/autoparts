#include "commun.h"
#include <signal.h>

static void Detruire_tout(void)
{
    Detruire_semaphores();
    Detruire_file_messages();
    Detruire_tampon_et_cpt();
}

static void Arret(int sig)
{
    (void) sig;
    Detruire_tout();
    printf("\n[Main] interruption, outils IPC détruits\n");
    exit(1);
}

int main(void)
{
    pid_t id;

    setvbuf(stdout, NULL, _IOLBF, 0);

    if (access("Fich", R_OK) == -1)
        Erreur("Fich");

    Creer_et_initialiser_semaphores();
    Creer_files_messages();
    Creer_et_attacher_tampon_et_cpt();
    Creer_tube();

    id = fork();
    if (id == -1)
        Erreur("fork");
    if (id == 0)
        Client();

    id = fork();
    if (id == -1)
        Erreur("fork");
    if (id == 0)
        Magasinier();

    signal(SIGINT, Arret);

    Detruire_tube();

    wait(NULL);
    wait(NULL);

    Detruire_tout();
    printf("[Main] fin du programme, outils IPC détruits\n");
    return 0;
}
