/* client.c : processus Client (représente les N clients) */

#include "commun.h"

/* ajout : fscanf ne découvre la fin qu'en essayant de lire ; on garde donc une
   ligne d'avance pour que fin_fich corresponde au fin(Fich) du pseudo-code */
static struct commande ligne;
static int fin_fich;

static void lire_avance(FILE *Fich)
{
    fin_fich = fscanf(Fich, "%d %d %d",
                      &ligne.num_client, &ligne.type_v, &ligne.num_piece) != 3;
}

static void lire(FILE *Fich, struct commande *mess)
{
    *mess = ligne;
    lire_avance(Fich);
}

static int Agenerer(void)
{
    return rand() % 2;
}

/* envoyer(Qcmd, mess) : Qcmd est la variable globale qcmd_id */
static void envoyer(struct commande mess)
{
    struct message msg = {1, mess};

    if (msgsnd(qcmd_id, &msg, sizeof(struct commande), 0) == -1)
        Erreur("[Client] msgsnd");   /* ajout : échec de l'envoi */
}

/* recu(Tube, mess) : tube est global, mess est passé par pointeur pour être rempli.
   Ne bloque jamais : read seulement si cpt_tube > 0. Retourne 1 si mess est reçu */
static int recu(struct commande *mess)
{
    P(MUTEX);
    if (tampon->cpt_tube > 0) {
        tampon->cpt_tube--;
        V(MUTEX);
        /* cpt_tube est augmenté après le write : le message est déjà là */
        if (read(tube[0], mess, sizeof(struct commande)) != sizeof(struct commande))
            Erreur("[Client] read");
        return 1;
    }
    V(MUTEX);
    return 0;
}

static void Afficher_Satisfaire(struct commande mess)
{
    printf("[Client] client %d satisfait : type %d, pièce %d\n",
           mess.num_client, mess.type_v, mess.num_piece);
}

void Client(void)
{
    FILE *Fich;
    struct commande mess = {0, 0, 0};
    int nb_cmd = 0;     /* commandes envoyées et pas encore satisfaites */

    close(tube[1]);     /* ajout : le Client ne fait que lire dans le tube */
    srand(getpid());    /* ajout : initialise le hasard de Agenerer */

    Fich = fopen("Fich", "r");
    if (Fich == NULL)
        Erreur("[Client] Fich");
    lire_avance(Fich);

    while (!fin_fich || nb_cmd != 0) {
        if (!fin_fich && Agenerer()) {
            lire(Fich, &mess);
            envoyer(mess);
            nb_cmd++;
            printf("[Client] commande envoyée : client %d, type %d, pièce %d\n",
                   mess.num_client, mess.type_v, mess.num_piece);
        }

        if (recu(&mess)) {
            Afficher_Satisfaire(mess);
            nb_cmd--;
        }
    }

    fclose(Fich);
    close(tube[0]);                /* ajout : libère le tube */
    printf("[Client] fin\n");
    exit(0);                       /* ajout : le fils ne doit pas revenir dans main */
}
