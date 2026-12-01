/* magasinier.c : processus Magasinier (le commerçant) */

#include "commun.h"

/* Noeud d'une liste de Tcmd : une commande de pièce en attente */
struct noeud {
    int num_client;
    int num_piece;
    struct noeud *svt;
};

/* Structures locales au magasinier (elles ne sont pas partagées) */
static struct noeud *Tcmd[Nv];   /* une liste par type, dans l'ordre d'arrivée */
static struct noeud *Queue[Nv];  /* dernier maillon de chaque liste (valable si la liste n'est pas vide) */
static int Tverif[Nv][Np];       /* nombre de commandes en attente par type et par pièce */

/* Ajoute la commande en fin de liste de son type (pour garder l'ordre d'arrivée)
   et compte la pièce dans Tverif */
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
        Queue[cmd.type_v]->svt = nouveau;   /* ajout direct, sans reparcourir la liste */
    Queue[cmd.type_v] = nouveau;

    Tverif[cmd.type_v][cmd.num_piece]++;
}

/* Une commande ne peut compléter que le véhicule de son propre type :
   on ne regarde donc que la ligne type_v de Tverif.
   Retourne type_v si chaque pièce a au moins une commande, sinon -1 */
static int Verifier_vehicule(int type_v)
{
    int j;

    for (j = 0; j < Np; j++)
        if (Tverif[type_v][j] == 0)
            return -1;   /* inutile de regarder la suite */

    /* Véhicule complet : ces Np commandes seront servies par ce véhicule */
    for (j = 0; j < Np; j++)
        Tverif[type_v][j]--;
    return type_v;
}

/* Un véhicule de type type_v est arrivé : on le dissocie et on sert, pour chaque pièce,
   la plus ancienne commande. Un seul parcours de la liste suffit, puisqu'elle est
   dans l'ordre d'arrivée : on sert une commande si sa pièce n'a pas encore été donnée. */
static void Satisfaire_requetes(int type_v)
{
    int piece_donnee[Np] = {0};
    int reste = Np;                  /* pièces du véhicule pas encore données */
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

            /* On retire le noeud de la liste puis on le libère */
            a_liberer = p;
            p = p->svt;
            if (prec == NULL)
                Tcmd[type_v] = p;
            else
                prec->svt = p;
            if (p == NULL)
                Queue[type_v] = prec;   /* on a retiré le dernier maillon */
            free(a_liberer);
        } else {
            prec = p;
            p = p->svt;
        }
    }
}

/* En fin de programme, s'il reste des commandes qui n'ont jamais complété un véhicule,
   on les signale et on libère la mémoire */
static void Liberer_commandes_restantes(void)
{
    int i;
    struct noeud *p;

    for (i = 0; i < Nv; i++)
        while (Tcmd[i] != NULL) {
            p = Tcmd[i];
            Tcmd[i] = p->svt;
            printf("[Magasinier] commande non satisfaite : client %d, type %d, pièce %d\n",
                   p->num_client, i, p->num_piece);
            free(p);
        }
}

void Magasinier(void)
{
    struct message mess;
    int num_v_atteint;
    int type_v;
    int t = 0;            /* indice de prélèvement dans Tv (seul le magasinier retire) */
    int fin_cmd_p = 0;    /* passe à 1 quand le client a fini d'envoyer ses commandes */
    int nb_cmd = 0;       /* véhicules commandés et pas encore reçus */
    pid_t id;

    /* Le magasinier écrit dans le tube mais ne le lit jamais */
    close(tube[0]);
    printf("[Magasinier] début\n");

    do {
        if (!fin_cmd_p) {
            /* IPC_NOWAIT : s'il n'y a pas de commande, on ne bloque pas,
               pour pouvoir quand même surveiller l'arrivée des véhicules */
            if (msgrcv(qcmd_id, &mess, sizeof(struct commande), 1, IPC_NOWAIT) != -1) {
                if (mess.cmd.type_v == -1) {
                    fin_cmd_p = 1;
                    printf("[Magasinier] le client a fini d'envoyer ses commandes\n");
                } else if (mess.cmd.type_v < 0 || mess.cmd.type_v >= Nv
                           || mess.cmd.num_piece < 0 || mess.cmd.num_piece >= Np) {
                    /* Évite de sortir des tableaux Tcmd et Tverif */
                    printf("[Magasinier] commande invalide ignorée : client %d, type %d, pièce %d\n",
                           mess.cmd.num_client, mess.cmd.type_v, mess.cmd.num_piece);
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
                            close(tube[1]);   /* le fournisseur n'utilise pas le tube */
                            Fournisseur(num_v_atteint);
                            exit(0);   /* sécurité : le fils ne doit jamais revenir dans le Magasinier */
                        }
                        nb_cmd++;
                    }
                }
            }
        }

        /* On teste cpt sous mutex au lieu de faire un P sur un sémaphore "plein" :
           ainsi le magasinier ne se bloque pas quand Tv est vide et peut continuer
           à recevoir des commandes */
        P(MUTEX);
        if (tampon->cpt > 0) {
            V(MUTEX);
            /* Seul le magasinier retire de Tv, donc la lecture de Tv[t] n'a pas besoin
               de mutex : la case est pleine tant qu'on n'a pas fait V(NVIDE) */
            type_v = tampon->Tv[t];
            t = (t + 1) % M;
            P(MUTEX);
            tampon->cpt--;
            V(MUTEX);
            V(NVIDE);   /* une case de plus pour les fournisseurs */
            nb_cmd--;
            printf("[Magasinier] véhicule de type %d reçu, dissociation\n", type_v);
            Satisfaire_requetes(type_v);
        } else
            V(MUTEX);
    } while (!fin_cmd_p || nb_cmd != 0);

    /* Tous les véhicules sont reçus : on récupère les fournisseurs terminés
       pour ne pas laisser de processus zombies */
    while (wait(NULL) > 0)
        ;

    Liberer_commandes_restantes();
    close(tube[1]);   /* le client verra la fin du tube */
    printf("[Magasinier] fin\n");
    exit(0);
}
