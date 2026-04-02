/*********************************************************************
* proto_tdd_v4 -  émetteur                                           *
* TRANSFERT DE DONNEES  v4                                           *
*                                                                    *
* Protocole Selective Repeat                                                *
* Jefrey SANCHEZ REYES - Univ. de Toulouse III-Paul Sabatier         *
**********************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"
#include "stdlib.h"
#include "unistd.h"
#define NUMEROTATION 16
#define MAX_TIME 100 //temps max temporisateur
#define MAX_RETRANS 3


/* =============================== */
/* Programme principal - émetteur  */
/* =============================== */
int main (int argc, char* argv[]){
    /* Données */
    unsigned char message[MAX_INFO]; //Message de l'application
    int taille_msg; //taille du message
    paquet_t tab_p[NUMEROTATION]; //Tableau de Paquets a envoyer par le protocole
    paquet_t pack; //Paquets d'acquittements
    int evt; //Timeout ou paquet reçu
    int win_size = 4; //taille de la fenetre par défait
    int curseur = 0;// curseur de la fenetre d'émission
    int borne_inf = 0;
    int fin = 0;
    int acked[NUMEROTATION] = {0};
    

    //taille fenetre passé en argv[1]
    if(argc > 2){
        fprintf(stderr,"Nombre incorrecte d'arguments\n");
        printf("Usage: %s <window_size>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    if(argc == 2) win_size = atoi(argv[1]);
    if(win_size <= 0 || win_size > NUMEROTATION / 2){
        fprintf(stderr,"La taille de la fenetre doit être comprise entre 1 et %d\n",NUMEROTATION / 2);
        exit(EXIT_FAILURE);
    }
    printf("Taille de la fenetre: %d\n", win_size);
    init_reseau(EMISSION);


    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport V4 côté émetteur.\n");
    
    /* Tant que l'émetteur a des données à envoyer */
    while(1){
        /*tant qu'on a encore des données a récuperer 
            et le curseur est dans la fenetre
            et ON A LE DROIT d'envoyer
        */
       if(!fin && dans_fenetre(borne_inf,curseur,win_size)){ // on envoie jusqu'a ce que curseur soit encore dans la fenetre
            /* On récupere le message de la couche application*/
            de_application(message,&taille_msg);
            //si on n'a plus de donné à lire alors on est à la fin
            if(taille_msg == 0){
                printf("Plus de donné à lire, c'est la FIN!\n");
                fin = 1;
            } else {
                //On construit les paquets
                printf("Construction du paquet...");
                construire_paquet(&tab_p[curseur],DATA,taille_msg,message,curseur);
                printf("Paquet %d construit\n", curseur);
                //On envoie le paquet
                vers_reseau(&tab_p[curseur]);
                printf("Envoie du paquet %d\n",curseur); 
                //Ack du paquet envoyé est mis a 0 car on vient de l'envoyer
                acked[curseur] = 0;
                //test si on a deja démarrer le timer pour ce paquet
                if (!test_temporisateur(curseur)) {
                    //demarre le timer pour ce paquet
                    depart_temporisateur_num(curseur, MAX_TIME);
                    printf("Timer %d demarre!\n", curseur);
                } else {
                    printf("Timer %d déjà en marche (pas redémarré)\n", curseur);
                }
                //incremente le curseur
                curseur = inc(curseur,NUMEROTATION);
                printf("Prochain paquet a envoyer %d\n",curseur);
            }
        } else {
                //On ne peut plus envoyer
                /* On est a la fin du message */
                if(fin && borne_inf == curseur){
                    break;
                }
                //on recupere l'evenement
                evt = attendre();
                //si timeout d'un timer x on retransmet ce paquet x
                if(evt != -1){
                    //On recupere le numéro du paquet a retransmettre
                    int num_seq = evt;
                    printf("Timer %d a expiré\n", num_seq);
                    //si le packet avec num_seq n'a pas été acquitté avant on retransmet
                    if(!acked[num_seq]){
                        //On rettransmet le paquet
                        printf("Retransmission...\n");
                        vers_reseau(&tab_p[num_seq]);
                        printf("Retransmission du paquet %d\n", num_seq);
                        depart_temporisateur_num(num_seq,MAX_TIME);
                        printf("On redemarre le temporisateur %d\n", num_seq);
                    }
                }else{
                    //ACK reçu
                    //on recupere l'ACK
                    de_reseau(&pack);
                    if(pack.type == ACK && dans_fenetre(borne_inf,pack.num_seq,win_size) && verifier_somme_controle(pack)){
                        //on indique dans le tableau d'ack qu'on l'a bien reçu
                        int num_seq = pack.num_seq;
                        acked[num_seq] = 1;
                        printf("ACK %d est reçu\n",num_seq);
                        arret_temporisateur_num(num_seq);
                        printf("Temporisateur %d arreté\n",num_seq);
                        //si l'ack de la borne inf est récu on decale la fenêtre
                        while(acked[borne_inf]){
                            acked[borne_inf] = 0;// on remet a 0 l'ack de la borne inf
                            borne_inf = inc(borne_inf,NUMEROTATION);
                            
                        }
                    }    
                }
        }

    }
    printf("[TRP] Fin execution protocole transfert de donnees V4 (TDD).\n");
    return 0;
}