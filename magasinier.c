#include "commun.h"
#include <errno.h>

struct noeud {
    struct commande cmd;
    struct noeud *svt;
};

static struct noeud *Tcmd[Nv];
static struct noeud *Queue[Nv];
static int Tverif[Nv][Np];

static void Afficher(const char *evenement, struct commande cmd)
{
    printf("[Magasinier] %s : client %d, type %d, pièce %d\n",
           evenement, cmd.num_client, cmd.type_v, cmd.num_piece);
}

static void Enregistrer_cmd(struct commande cmd)
{
    struct noeud *nouveau = malloc(sizeof(struct noeud));

    if (nouveau == NULL)
        Erreur("malloc");
    nouveau->cmd = cmd;
    nouveau->svt = NULL;

    if (Tcmd[cmd.type_v] == NULL)
        Tcmd[cmd.type_v] = nouveau;
    else
        Queue[cmd.type_v]->svt = nouveau;
    Queue[cmd.type_v] = nouveau;

    Tverif[cmd.type_v][cmd.num_piece]++;
}

static int Verifier_vehicule(void)
{
    int i, j;

    for (i = 0; i < Nv; i++) {
        j = 0;
        while (j < Np && Tverif[i][j] > 0)
            j++;
        if (j == Np) {
            for (j = 0; j < Np; j++)
                Tverif[i][j]--;
            return i;
        }
    }
    return -1;
}

static void Ecrire_tube(struct commande cmd)
{
    if (write(tube[1], &cmd, sizeof(struct commande)) != sizeof(struct commande))
        Erreur("[Magasinier] write");
}

static void Supprimer_cmd(int type_v, struct noeud *prec, struct noeud *p)
{
    if (prec == NULL)
        Tcmd[type_v] = p->svt;
    else
        prec->svt = p->svt;
    if (p->svt == NULL)
        Queue[type_v] = prec;
    free(p);
}

static void Satisfaire_requetes(int type_v)
{
    int piece_donnee[Np] = {0};
    int reste = Np;
    struct noeud *p = Tcmd[type_v];
    struct noeud *prec = NULL;
    struct noeud *svt;

    while (reste > 0) {
        svt = p->svt;
        if (!piece_donnee[p->cmd.num_piece]) {
            piece_donnee[p->cmd.num_piece] = 1;
            reste--;
            Afficher("pièce envoyée", p->cmd);
            Ecrire_tube(p->cmd);
            Supprimer_cmd(type_v, prec, p);
        } else {
            prec = p;
        }
        p = svt;
    }

    P(MUTEX);
    tampon->cpt_tube += Np;
    V(MUTEX);
}

static int recu(struct commande *mess)
{
    struct message msg;

    if (msgrcv(qcmd_id, &msg, sizeof(struct commande), 1, IPC_NOWAIT) == -1) {
        if (errno != ENOMSG)
            Erreur("[Magasinier] msgrcv");
        return 0;
    }
    *mess = msg.cmd;
    return 1;
}

static void Creer_fournisseur(int type_v)
{
    pid_t id;

    printf("[Magasinier] véhicule de type %d complet, création d'un fournisseur\n", type_v);
    id = fork();
    if (id == -1)
        Erreur("fork");
    if (id == 0) {
        close(tube[1]);
        Fournisseur(type_v);
    }
}

void Magasinier(void)
{
    struct commande mess;
    int num_v_atteint = -1;
    int type_v;
    int t = 0;
    int nb_recues = 0;
    int nb_cmd = 0;

    close(tube[0]);
    printf("[Magasinier] début\n");

    do {
        if (nb_recues < N) {
            if (recu(&mess)) {
                nb_recues++;
                Afficher("commande reçue", mess);
                Enregistrer_cmd(mess);
                num_v_atteint = Verifier_vehicule();
                if (num_v_atteint != -1) {
                    Creer_fournisseur(mess.type_v);
                    nb_cmd++;
                    num_v_atteint = -1;
                }
            }
        }

        P(MUTEX);
        if (tampon->cpt != 0) {
            V(MUTEX);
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
    } while (!(nb_recues == N && nb_cmd == 0));

    close(tube[1]);

    while (wait(NULL) > 0)
        ;

    printf("[Magasinier] fin\n");
    exit(0);
}
