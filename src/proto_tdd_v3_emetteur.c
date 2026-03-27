/*********************************************************************
* proto_tdd_v3 -  émetteur                                           *
* TRANSFERT DE DONNEES  v3                                           *
*                                                                    *
* Protocole Go-back-N                                                *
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
    int new_base;
    

    //taille fenetre passé en argv[1]
    if(argc > 2){
        fprintf(stderr,"Nombre incorrecte d'arguments\n");
        printf("Usage: %s <window_size>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    if(argc == 2) win_size = atoi(argv[1]);
    if(win_size <= 0 || win_size >= NUMEROTATION){
        fprintf(stderr,"La taille de la fenetre doit être comprise entre 1 et %d\n", NUMEROTATION-1);
        exit(EXIT_FAILURE);
    }
    printf("Taille de la fenetre: %d\n", win_size);
    init_reseau(EMISSION);


    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport V3 côté émetteur.\n");
    int nb_retrans = 0;
    /* On récupere le mmessage de la couche application*/
    

    /* Tant que l'émetteur a des données à envoyer */
    while(1){
        if(!fin && dans_fenetre(borne_inf, curseur, win_size)){
            de_application(message,&taille_msg);
            if(taille_msg == 0){
                fin = 1;
            } else{
                /* Construction des paquet a transmettre 
            La somme de controle est géneré dans cette construction de paquet
            grace à l'appel de la fonction generer_somme_controle
            */
            printf("Contructions du paquet...\n");
            construire_paquet(&tab_p[curseur],DATA,taille_msg,message,curseur);
            printf("Paquet construit\n");
            printf("On envoie le paquet %d\n",curseur);
            //envoie le paquet designé par le curseur
            vers_reseau(&tab_p[curseur]);
            printf("Paquet envoyé!\n");
            
            
            if(curseur == borne_inf){
                printf("Timer démarre\n");
                depart_temporisateur(MAX_TIME);
            }
            curseur = inc(curseur,NUMEROTATION);
            printf("[S] next after inc = %d\n", curseur);
            }
            
        } else{// on ne peut plus envoyer

            if(fin && borne_inf == curseur) break;
            evt = attendre();
            
            //reçoit un ACK
            if(evt == PAQUET_RECU){
                de_reseau(&pack);
                new_base = inc(pack.num_seq,NUMEROTATION);
                printf("[S] curseur after inc = %d\n", curseur);
                printf("[S] base=%d next=%d recv ACK(type=%d, num=%d) new_base=%d\n",
                    borne_inf, curseur, pack.type, pack.num_seq, new_base);
                if((ACK == pack.type) && dans_fenetre(borne_inf,new_base,win_size + 1) && verifier_somme_controle(pack)){
                    printf("On a récu l'ACK %d\n", pack.num_seq);
                    printf("[S] ACK accepté -> base devient %d\n", new_base);
                    //on décale la fenetre de façon cumulative
                    borne_inf = new_base;
                    nb_retrans = 0;
                    //on arrete le timer
                    arret_temporisateur();
                    if(curseur != borne_inf && !test_temporisateur(1)){
                        depart_temporisateur(MAX_TIME);
                    }
                }
            }else{//retransmission avec go back N
                if (fin) {
                    nb_retrans++;
                    if (nb_retrans >= MAX_RETRANS) {
                        printf("[TRP] Dernier ACK probablement perdu -> arrêt après %d timeouts.\n", nb_retrans);
                        return 1; // ou return 0/1 selon consigne
                    }
                }
                int i = borne_inf;
                depart_temporisateur(MAX_TIME);
                while(i != curseur){
                    vers_reseau(&tab_p[i]);
                    i = inc(i,NUMEROTATION);
                    
                }
            }
        }
        
    }
    printf("[TRP] Fin execution protocole transfert de donnees V3 (TDD).\n");
    return 0;
}