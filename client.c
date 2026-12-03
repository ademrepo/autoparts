/* client.c : processus Client (représente les N clients) */

#include "commun.h"

static int Agenerer(void)
{
    return rand() % 2;
}

static int lire(FILE *fich, struct commande *cmd)
{
    return fscanf(fich, "%d %d %d", &cmd->num_client, &cmd->type_v, &cmd->num_piece) == 3;
}

static void envoyer(struct commande cmd)
{
    struct message msg;

    msg.mtype = 1;
    msg.cmd = cmd;
    if (msgsnd(qcmd_id, &msg, sizeof(struct commande), 0) == -1) {
        perror("[Client] msgsnd");
        exit(1);
    }
}

void Client(void)
{
    FILE *fich;
    struct commande mess;
    struct commande resultat;
    int nb_cmd = 0;     /* commandes envoyées pas encore traitées */
    int envoye_f = 0;   /* 1 quand le message de fin est envoyé */
    int fin_fich;

    close(tube[1]);
    srand(getpid());

    fich = fopen("Fich", "r");
    if (fich == NULL) {
        perror("[Client] Fich");
        /* prévenir le Magasinier pour qu'il n'attende pas indéfiniment */
        mess.type_v = -1;
        envoyer(mess);
        exit(1);
    }

    fin_fich = !lire(fich, &mess);

    while (!envoye_f || nb_cmd > 0) {
        if (!fin_fich) {
            if (Agenerer()) {
                /* -1 est réservé au message de fin */
                if (mess.type_v == -1)
                    printf("[Client] ligne de Fich invalide ignorée : client %d, type -1\n",
                           mess.num_client);
                else {
                    envoyer(mess);
                    nb_cmd++;
                    printf("[Client] commande envoyée : client %d, type %d, pièce %d\n",
                           mess.num_client, mess.type_v, mess.num_piece);
                }
                fin_fich = !lire(fich, &mess);
            }
        } else if (!envoye_f) {
            mess.type_v = -1;
            envoyer(mess);
            envoye_f = 1;
            printf("[Client] fin des commandes envoyée\n");
        }

        /* lire le tube seulement s'il y a un résultat (pas de blocage) */
        P(MUTEX);
        if (tampon->cpt_tube > 0) {
            tampon->cpt_tube--;
            V(MUTEX);
            if (read(tube[0], &resultat, sizeof(struct commande)) != sizeof(struct commande)) {
                perror("[Client] read");
                exit(1);
            }
            if (resultat.num_piece == -1)
                printf("[Client] commande du client %d non satisfaite (type %d)\n",
                       resultat.num_client, resultat.type_v);
            else
                printf("[Client] client %d satisfait : type %d, pièce %d\n",
                       resultat.num_client, resultat.type_v, resultat.num_piece);
            nb_cmd--;
        } else
            V(MUTEX);
    }

    fclose(fich);
    close(tube[0]);
    printf("[Client] fin\n");
    exit(0);
}
