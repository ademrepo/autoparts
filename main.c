/* main.c : structure générale du programme */

#include "commun.h"
#include <signal.h>

/* "détruire tout" */
static void Detruire_tout(void)
{
    Detruire_semaphores();
    Detruire_file_messages();
    Detruire_tampon_et_cpt();
}

/* ajout : Ctrl+C tue aussi le Client, le Magasinier et les Fournisseurs (même
   groupe de processus). Sans ce traitant, main mourrait aussi et les IPC
   (créés avec IPC_PRIVATE) resteraient dans ipcs jusqu'au redémarrage */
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

    /* ajout : évite les affichages mélangés ou dupliqués après fork */
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* ajout : sans Fich, le Magasinier attendrait ses N commandes sans fin */
    if (access("Fich", R_OK) == -1)
        Erreur("Fich");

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

    /* installé après les fork : les fils gardent le comportement par défaut
       et meurent sur Ctrl+C, seul main fait le ménage */
    signal(SIGINT, Arret);

    /* ajout : main n'utilise pas le tube, il ferme ses extrémités tout de suite */
    Detruire_tube();

    wait(NULL);
    wait(NULL);

    Detruire_tout();
    printf("[Main] fin du programme, outils IPC détruits\n");   /* ajout : trace */
    return 0;
}
