/* client.c : VERSION DE TEST (bouchon), à remplacer par celle du coéquipier */

#include "commun.h"

void Client(void)
{
    FILE *f;
    struct message mess;
    struct commande cmd;
    int nb_cmd = 0;   /* commandes envoyées et pas encore satisfaites */

    close(tube[1]);   /* le client ne fait que lire le tube */

    f = fopen("Fich", "r");
    if (f == NULL)
        perror("fopen Fich");   /* on envoie quand même -1, sinon le Magasinier attend sans fin */

    mess.mtype = 1;
    if (f != NULL) {
        while (fscanf(f, "%d %d %d", &mess.cmd.num_client, &mess.cmd.type_v,
                      &mess.cmd.num_piece) == 3) {
            if (msgsnd(qcmd_id, &mess, sizeof(struct commande), 0) == -1) {
                perror("msgsnd");
                exit(1);
            }
            printf("[Client] commande envoyée : client %d, type %d, pièce %d\n",
                   mess.cmd.num_client, mess.cmd.type_v, mess.cmd.num_piece);
            nb_cmd++;
        }
        fclose(f);
    }

    mess.cmd.num_client = -1;
    mess.cmd.type_v = -1;       /* fin des commandes */
    mess.cmd.num_piece = -1;
    if (msgsnd(qcmd_id, &mess, sizeof(struct commande), 0) == -1) {
        perror("msgsnd");
        exit(1);
    }

    /* On lit seulement après tous les envois : le read bloquant ne risque pas
       de retenir des commandes. read renvoie 0 quand le Magasinier ferme le tube */
    while (read(tube[0], &cmd, sizeof(struct commande)) == sizeof(struct commande)) {
        printf("[Client] client %d satisfait : type %d, pièce %d\n",
               cmd.num_client, cmd.type_v, cmd.num_piece);
        nb_cmd--;
    }
    printf("[Client] fin, commandes non satisfaites : %d\n", nb_cmd);

    close(tube[0]);
    exit(0);
}
