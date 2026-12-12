/* magasinier.c : processus Magasinier (le commerçant) */

#include "commun.h"
#include <errno.h>

/* une commande en attente, dans la liste de son type */
struct noeud {
    struct commande cmd;
    struct noeud *svt;
};

static struct noeud *Tcmd[Nv];   /* commandes en attente par type, dans l'ordre d'arrivée */
static struct noeud *Queue[Nv];  /* dernier noeud de chaque liste */
static int Tverif[Nv][Np];       /* commandes en attente par type et pièce */

/* ajout : une ligne de trace pour une commande */
static void Afficher(const char *evenement, struct commande cmd)
{
    printf("[Magasinier] %s : client %d, type %d, pièce %d\n",
           evenement, cmd.num_client, cmd.type_v, cmd.num_piece);
}

/* Ajoute la commande en fin de liste (ordre d'arrivée) et la compte dans Tverif */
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

/* Retourne le premier type dont toutes les pièces sont commandées, sinon -1.
   Les commandes de ce véhicule sont retirées de Tverif */
static int Verifier_vehicule(void)
{
    int i, j;

    for (i = 0; i < Nv; i++) {
        j = 0;
        while (j < Np && Tverif[i][j] > 0)   /* s'arrête à la première pièce manquante */
            j++;
        if (j == Np) {                       /* aucune pièce manquante : véhicule complet */
            for (j = 0; j < Np; j++)
                Tverif[i][j]--;
            return i;
        }
    }
    return -1;
}

/* Après un Ecrire_tube, il faut augmenter cpt_tube : toujours après le write,
   jamais avant, sinon le Client pourrait lire un tube vide */
static void Ecrire_tube(struct commande cmd)
{
    /* ajout : sans ce test, cpt_tube pourrait annoncer un message jamais écrit */
    if (write(tube[1], &cmd, sizeof(struct commande)) != sizeof(struct commande))
        Erreur("[Magasinier] write");
}

/* ajout : répondre à une commande qui ne sera jamais servie */
static void Refuser_cmd(struct commande cmd)
{
    cmd.num_piece = REFUS;
    Ecrire_tube(cmd);
    P(MUTEX);
    tampon->cpt_tube++;
    V(MUTEX);
}

/* Retire p de la liste du type ; prec est le noeud précédent (NULL si p est en tête) */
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

/* Sert, pour chaque pièce, la plus ancienne commande */
static void Satisfaire_requetes(int type_v)
{
    int piece_donnee[Np] = {0};
    int reste = Np;
    struct noeud *p = Tcmd[type_v];
    struct noeud *prec = NULL;
    struct noeud *svt;

    /* le véhicule n'a été commandé que parce que les Np pièces sont attendues :
       elles sont forcément toutes dans la liste */
    while (reste > 0) {
        svt = p->svt;
        if (!piece_donnee[p->cmd.num_piece]) {
            piece_donnee[p->cmd.num_piece] = 1;
            reste--;
            Afficher("pièce envoyée", p->cmd);
            Ecrire_tube(p->cmd);
            Supprimer_cmd(type_v, prec, p);
        } else {
            prec = p;   /* pièce déjà donnée : la commande attend le prochain véhicule */
        }
        p = svt;
    }

    /* ajout : annoncer les résultats au Client ; un seul P/V pour les Np pièces */
    P(MUTEX);
    tampon->cpt_tube += Np;
    V(MUTEX);
}

/* ajout : commandes qui n'ont jamais complété un véhicule */
static void Liberer_commandes_restantes(void)
{
    int i;

    for (i = 0; i < Nv; i++)
        while (Tcmd[i] != NULL) {
            Afficher("commande non satisfaite", Tcmd[i]->cmd);
            Refuser_cmd(Tcmd[i]->cmd);
            Supprimer_cmd(i, NULL, Tcmd[i]);
        }
}

/* ajout : hors limites, la commande ferait sortir des tableaux */
static int Commande_valide(struct commande cmd)
{
    return cmd.type_v >= 0 && cmd.type_v < Nv && cmd.num_piece >= 0 && cmd.num_piece < Np;
}

/* recu(Qcmd, mess) : IPC_NOWAIT, ne bloque jamais. Retourne 1 si mess est reçu */
static int recu(struct commande *mess)
{
    struct message msg;

    if (msgrcv(qcmd_id, &msg, sizeof(struct commande), 1, IPC_NOWAIT) == -1) {
        if (errno != ENOMSG)   /* ajout : ENOMSG = file vide, le reste est une erreur */
            Erreur("[Magasinier] msgrcv");
        return 0;
    }
    *mess = msg.cmd;
    return 1;
}

/* Créer(Fournisseur(type_v)) : un processus fils par véhicule commandé */
static void Creer_fournisseur(int type_v)
{
    pid_t id;

    printf("[Magasinier] véhicule de type %d complet, création d'un fournisseur\n", type_v);
    id = fork();
    if (id == -1)                  /* ajout : échec du fork */
        Erreur("fork");
    if (id == 0) {
        close(tube[1]);            /* ajout : tube inutile au fils */
        Fournisseur(type_v);       /* se termine par exit(0), ne revient pas */
    }
}

void Magasinier(void)
{
    struct commande mess;
    int num_v_atteint = -1;
    int type_v;
    int t = 0;            /* indice de prélèvement dans Tv */
    int fin_cmd_p = 0;
    int nb_cmd = 0;       /* véhicules commandés pas encore reçus */

    close(tube[0]);                  /* ajout : le Magasinier ne fait qu'écrire */
    printf("[Magasinier] début\n");  /* ajout : trace */

    do {   /* Repeter ... Jusqu'à : do ... while (!condition) */
        if (!fin_cmd_p) {
            /* recu() ne bloque jamais : on passe ensuite à la surveillance de Tv */
            if (recu(&mess)) {
                if (mess.type_v != -1) {
                    if (!Commande_valide(mess)) {               /* ajout */
                        Afficher("commande invalide refusée", mess);
                        Refuser_cmd(mess);
                    } else {
                        Afficher("commande reçue", mess);       /* ajout : trace */
                        Enregistrer_cmd(mess);
                        num_v_atteint = Verifier_vehicule();
                        if (num_v_atteint != -1) {
                            Creer_fournisseur(mess.type_v);
                            nb_cmd++;
                            num_v_atteint = -1;
                        }
                    }
                } else {
                    fin_cmd_p = 1;
                    printf("[Magasinier] le client a fini d'envoyer ses commandes\n");
                }
            }
        }

        /* test de cpt au lieu d'un P bloquant sur Tv */
        P(MUTEX);
        if (tampon->cpt != 0) {
            V(MUTEX);
            type_v = tampon->Tv[t];    /* seul le Magasinier retire de Tv */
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
    } while (!(fin_cmd_p && nb_cmd == 0));

    Liberer_commandes_restantes();   /* ajout */
    close(tube[1]);                  /* ajout : libère le tube */

    /* ajout : évite les zombies ; en dernier, car il n'y a plus rien d'autre à faire */
    while (wait(NULL) > 0)
        ;

    printf("[Magasinier] fin\n");
    exit(0);                         /* ajout : le fils ne doit pas revenir dans main */
}
