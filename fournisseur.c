/* fournisseur.c : processus Fournisseur (créé par le Magasinier pour un véhicule) */

#include "commun.h"

/* Simule la disponibilité du véhicule : renvoie 1 si prêt, 0 sinon */
static int Agenerer(void)
{
    return (rand() % 2) == 0;
}

void Fournisseur(int i)
{
    int delai = 1;       /* délai d'attente en secondes entre deux tentatives */
    int tentative = 1;

    /* Graine unique par processus pour que chaque fournisseur ait son propre hasard */
    srand((unsigned int) getpid());

    printf("[Fournisseur %d] commande reçue : véhicule de type %d\n",
           (int) getpid(), i);

    /* Boucle d'attente tant que le véhicule n'est pas généré */
    while (!Agenerer()) {
        printf("[Fournisseur %d] tentative %d échouée (type %d), attente...\n",
               (int) getpid(), tentative, i);
        tentative++;
        sleep(delai);
    }

    /* Attendre une case vide dans Tv avant de déposer */
    P(NVIDE);

    /* Accès exclusif des fournisseurs au tampon Tv et à l'indice de dépôt q */
    P(MUTEXF);
    tampon->Tv[tampon->q] = i;
    tampon->q = (tampon->q + 1) % M;
    printf("[Fournisseur %d] véhicule de type %d déposé dans Tv (tentative %d)\n",
           (int) getpid(), i, tentative);
    V(MUTEXF);

    /* Mise à jour du compteur de cases pleines protégé par MUTEX */
    P(MUTEX);
    tampon->cpt++;
    V(MUTEX);

    /* Le fils ne doit pas retourner dans le Magasinier */
    exit(0);
}
