/* fournisseur.c : processus Fournisseur */

#include "commun.h"

static int Agenerer(void)
{
    return (rand() % 2) == 0;
}

void Fournisseur(int i)
{
    int delai = 1;
    int tentative = 1;          /* ajout : numéro d'essai, pour les traces (printf) */
    int pid = (int) getpid();   /* ajout : pour le hasard et les traces */

    srand(pid);                 /* ajout : un hasard différent par fournisseur */

    printf("[Fournisseur %d] commande reçue : véhicule de type %d\n", pid, i);

    /* attendre que le véhicule soit prêt */
    while (!Agenerer()) {
        printf("[Fournisseur %d] tentative %d échouée (type %d), attente...\n",
               pid, tentative, i);
        tentative++;
        sleep(delai);           /* attendre(delai) */
    }

    /* attente d'une case vide */
    P(NVIDE);

    P(MUTEXF);
    tampon->Tv[tampon->q] = i;
    tampon->q = (tampon->q + 1) % M;
    V(MUTEXF);
    printf("[Fournisseur %d] véhicule de type %d déposé dans Tv (tentative %d)\n",
           pid, i, tentative);

    P(MUTEX);
    tampon->cpt++;
    V(MUTEX);

    exit(0);    /* ajout : le fils ne doit pas continuer le code du Magasinier */
}
