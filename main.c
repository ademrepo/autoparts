/* main.c : structure générale du programme (d'après le cours) */

#include "commun.h"

int main(void)
{
    pid_t id;

    /* Pas de tampon sur stdout : sinon un fork peut dupliquer des affichages
       pas encore écrits, et les lignes des processus se mélangent */
    setbuf(stdout, NULL);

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
        Client();          /* se termine par exit(0) */

    id = fork();
    if (id == -1) {
        perror("fork");
        exit(1);
    }
    if (id == 0)
        Magasinier();      /* se termine par exit(0) */

    /* Le père n'utilise pas le tube : il ferme ses deux extrémités tout de suite,
       sinon le Client ne verrait jamais la fin du tube */
    Detruire_tube();

    wait(NULL);
    wait(NULL);

    Detruire_semaphores();
    Detruire_file_messages();
    Detruire_tampon_et_cpt();
    printf("[Main] fin du programme, outils IPC détruits\n");
    return 0;
}
