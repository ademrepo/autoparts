/* magasinier.c : processus Magasinier (le commerçant) */

#include "commun.h"

struct noeud {
    int num_client;
    int num_piece;
    struct noeud *svt;
};

static struct noeud *Tcmd[Nv];   /* commandes en attente par type, dans l'ordre d'arrivée */
static struct noeud *Queue[Nv];  /* dernier noeud de chaque liste */
static int Tverif[Nv][Np];       /* commandes en attente par type et pièce */

static void Enregistrer_cmd(struct commande cmd)
{
    struct noeud *nouveau;

    nouveau = (struct noeud *) malloc(sizeof(struct noeud));
    if (nouveau == NULL) {
        perror("malloc");
        exit(1);
    }
    nouveau->num_client = cmd.num_client;
    nouveau->num_piece = cmd.num_piece;
    nouveau->svt = NULL;

    if (Tcmd[cmd.type_v] == NULL)
        Tcmd[cmd.type_v] = nouveau;
    else
        Queue[cmd.type_v]->svt = nouveau;
    Queue[cmd.type_v] = nouveau;

    Tverif[cmd.type_v][cmd.num_piece]++;
}

/* Retourne type_v si le véhicule est complet, sinon -1 */
static int Verifier_vehicule(int type_v)
{
    int j;

    for (j = 0; j < Np; j++)
        if (Tverif[type_v][j] == 0)
            return -1;

    for (j = 0; j < Np; j++)
        Tverif[type_v][j]--;
    return type_v;
}

/* Sert, pour chaque pièce, la plus ancienne commande */
static void Satisfaire_requetes(int type_v)
{
    int piece_donnee[Np] = {0};
    int reste = Np;
    struct noeud *p = Tcmd[type_v];
    struct noeud *prec = NULL;
    struct noeud *a_liberer;
    struct commande cmd;

    cmd.type_v = type_v;

    while (reste > 0 && p != NULL) {
        if (piece_donnee[p->num_piece] == 0) {
            piece_donnee[p->num_piece] = 1;
            reste--;

            cmd.num_client = p->num_client;
            cmd.num_piece = p->num_piece;
            write(tube[1], &cmd, sizeof(struct commande));
            printf("[Magasinier] pièce envoyée : client %d, type %d, pièce %d\n",
                   cmd.num_client, type_v, cmd.num_piece);

            a_liberer = p;
            p = p->svt;
            if (prec == NULL)
                Tcmd[type_v] = p;
            else
                prec->svt = p;
            if (p == NULL)
                Queue[type_v] = prec;
            free(a_liberer);
        } else {
            prec = p;
            p = p->svt;
        }
    }

    P(MUTEX);
    tampon->cpt_tube += Np - reste;
    V(MUTEX);
}

/* num_piece = -1 : commande jamais servie */
static void Refuser_cmd(int num_client, int type_v)
{
    struct commande cmd;

    cmd.num_client = num_client;
    cmd.type_v = type_v;
    cmd.num_piece = -1;
    write(tube[1], &cmd, sizeof(struct commande));
    P(MUTEX);
    tampon->cpt_tube++;
    V(MUTEX);
}

static void Liberer_commandes_restantes(void)
{
    int i;
    struct noeud *p;

    for (i = 0; i < Nv; i++) {
        while (Tcmd[i] != NULL) {
            p = Tcmd[i];
            Tcmd[i] = p->svt;
            printf("[Magasinier] commande non satisfaite : client %d, type %d, pièce %d\n",
                   p->num_client, i, p->num_piece);
            Refuser_cmd(p->num_client, i);
            free(p);
        }
        Queue[i] = NULL;
    }
}

void Magasinier(void)
{
    struct message mess;
    int num_v_atteint;
    int type_v;
    int t = 0;            /* indice de prélèvement dans Tv */
    int fin_cmd_p = 0;
    int nb_cmd = 0;       /* véhicules commandés pas encore reçus */
    pid_t id;

    close(tube[0]);
    printf("[Magasinier] début\n");

    do {
        if (!fin_cmd_p) {
            /* IPC_NOWAIT : ne pas bloquer, il faut aussi surveiller Tv */
            if (msgrcv(qcmd_id, &mess, sizeof(struct commande), 1, IPC_NOWAIT) != -1) {
                if (mess.cmd.type_v == -1) {
                    fin_cmd_p = 1;
                    printf("[Magasinier] le client a fini d'envoyer ses commandes\n");
                } else if (mess.cmd.type_v < 0 || mess.cmd.type_v >= Nv
                           || mess.cmd.num_piece < 0 || mess.cmd.num_piece >= Np) {
                    printf("[Magasinier] commande invalide refusée : client %d, type %d, pièce %d\n",
                           mess.cmd.num_client, mess.cmd.type_v, mess.cmd.num_piece);
                    Refuser_cmd(mess.cmd.num_client, mess.cmd.type_v);
                } else {
                    printf("[Magasinier] commande reçue : client %d, type %d, pièce %d\n",
                           mess.cmd.num_client, mess.cmd.type_v, mess.cmd.num_piece);
                    Enregistrer_cmd(mess.cmd);
                    num_v_atteint = Verifier_vehicule(mess.cmd.type_v);
                    if (num_v_atteint != -1) {
                        printf("[Magasinier] véhicule de type %d complet, création d'un fournisseur\n",
                               num_v_atteint);
                        id = fork();
                        if (id == -1) {
                            perror("fork");
                            exit(1);
                        }
                        if (id == 0) {
                            close(tube[1]);
                            Fournisseur(num_v_atteint);
                            exit(0);
                        }
                        nb_cmd++;
                    }
                }
            }
        }

        /* test de cpt au lieu d'un P, pour ne pas bloquer */
        P(MUTEX);
        if (tampon->cpt > 0) {
            V(MUTEX);
            /* seul le magasinier retire de Tv */
            type_v = tampon->Tv[t];
            t = (t + 1) % M;
            P(MUTEX);
            tampon->cpt--;
            V(MUTEX);
            V(NVIDE);
            nb_cmd--;
            printf("[Magasinier] véhicule de type %d reçu, dissociation\n", type_v);
            Satisfaire_requetes(type_v);
        } else
            V(MUTEX);
    } while (!fin_cmd_p || nb_cmd != 0);

    /* éviter les zombies */
    while (wait(NULL) > 0)
        ;

    Liberer_commandes_restantes();
    close(tube[1]);
    printf("[Magasinier] fin\n");
    exit(0);
}
