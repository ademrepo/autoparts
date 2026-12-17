#include "commun.h"

static int Agenerer(void)
{
    return rand() % 2;
}

void Fournisseur(int i)
{
    int delai = 1;
    int tentative = 1;
    int pid = (int) getpid();

    srand(pid);

    printf("[Fournisseur %d] commande reçue : véhicule de type %d\n", pid, i);

    while (!Agenerer()) {
        printf("[Fournisseur %d] tentative %d échouée (type %d), attente...\n",
               pid, tentative, i);
        tentative++;
        sleep(delai);
    }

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

    exit(0);
}
