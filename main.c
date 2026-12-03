/* main.c : structure générale du programme */

#include "commun.h"

int main(void)
{
    pid_t id;

    /* ajout : évite les affichages mélangés ou dupliqués après fork */
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* les identifiants sont globaux : les fonctions Creer_ n'ont pas de paramètres */
    Creer_et_initialiser_semaphores();
    Creer_files_messages();
    Creer_et_attacher_tampon_et_cpt();
    Creer_tube();

    id = fork();
    if (id == -1)           /* ajout : échec du fork */
        Erreur("fork");
    if (id == 0)
        Client();

    id = fork();
    if (id == -1)
        Erreur("fork");
    if (id == 0)
        Magasinier();

    /* ajout : main n'utilise pas le tube, il ferme ses extrémités tout de suite */
    Detruire_tube();

    wait(NULL);
    wait(NULL);

    /* "détruire tout" */
    Detruire_semaphores();
    Detruire_file_messages();
    Detruire_tampon_et_cpt();
    printf("[Main] fin du programme, outils IPC détruits\n");   /* ajout : trace */
    return 0;
}
