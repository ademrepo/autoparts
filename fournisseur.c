/* fournisseur.c : VERSION DE TEST (bouchon), à remplacer par celle du coéquipier */

#include "commun.h"

void Fournisseur(int i)
{
    srand(getpid());   /* un hasard différent pour chaque fournisseur */

    while (rand() % 2 == 0)   /* tant que non Agenerer() */
        sleep(1);             /* attendre(delai) */

    P(NVIDE);

    P(MUTEXF);
    tampon->Tv[tampon->q] = i;
    tampon->q = (tampon->q + 1) % M;
    V(MUTEXF);

    P(MUTEX);
    tampon->cpt++;
    V(MUTEX);

    printf("[Fournisseur %d] véhicule de type %d déposé dans Tv\n", (int) getpid(), i);
    exit(0);
}
