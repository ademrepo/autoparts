/* main.c : structure générale du programme */

#include "commun.h"

int main(void)
{
    pid_t id;

    /* évite les affichages mélangés ou dupliqués après fork */
    setvbuf(stdout, NULL, _IOLBF, 0);

    Creer_et_initialiser_semaphores();
    Creer_file_messages();
    Creer_et_attacher_tampon_et_cpt();
    Creer_tube();

    id = fork();
    if (id == -1) {
        perror("fork");
        exit(1);
    }
    if (id == 0)
        Client();

    id = fork();
    if (id == -1) {
        perror("fork");
        exit(1);
    }
    if (id == 0)
        Magasinier();

    Detruire_tube();

    wait(NULL);
    wait(NULL);

    Detruire_semaphores();
    Detruire_file_messages();
    Detruire_tampon_et_cpt();
    printf("[Main] fin du programme, outils IPC détruits\n");
    return 0;
}
