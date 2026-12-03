/* fournisseur.c : processus Fournisseur */

#include "commun.h"

static int Agenerer(void)
{
    return (rand() % 2) == 0;
}

void Fournisseur(int i)
{
    int delai = 1;
    int tentative = 1;

    srand((unsigned int) getpid());

    printf("[Fournisseur %d] commande reçue : véhicule de type %d\n",
           (int) getpid(), i);

    /* attendre que le véhicule soit prêt */
    while (!Agenerer()) {
        printf("[Fournisseur %d] tentative %d échouée (type %d), attente...\n",
               (int) getpid(), tentative, i);
        tentative++;
        sleep(delai);
    }
/* attente d'une case vide */
    P(NVIDE);

    P(MUTEXF);
    tampon->Tv[tampon->q] = i;
    tampon->q = (tampon->q + 1) % M;
    V(MUTEXF);
    printf("[Fournisseur %d] véhicule de type %d déposé dans Tv (tentative %d)\n",
           (int) getpid(), i, tentative);

    P(MUTEX);
    tampon->cpt++;
    V(MUTEX);

    exit(0);
}
