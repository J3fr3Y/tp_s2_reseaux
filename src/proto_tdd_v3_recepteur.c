/*********************************************************************
* proto_tdd_v3 - récepteur                                           *
* TRANSFERT DE DONNEES  v3                                           *
*                                                                    *
* Protocole avec go back N                                           *
* Jefrey SANCHEZ REYES - Univ. de Toulouse III-Paul Sabatier         *
**********************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"
#define NUMEROTATION 16

/* =============================== */
/* Programme principal - récepteur */
/* =============================== */
int main (int argc, char* argv[]){
    /* Données */
    unsigned char message[MAX_INFO]; //Message de l'application
    paquet_t paquet_recu; //Paquet reçu par le protocole
    paquet_t pack; //Paquet d'acquittements
    uint8_t fin = 0;// condition d'arret de la boucle
    int num_seq = 0;//Numéro de séquence du paquet attendu
    int dernier_ok =  NUMEROTATION - 1;

    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport V3 côté récepteur.\n");

    /* Tant qu'on reçoit des paquets*/
    while(!fin){
        /* On récupere le paquet de la couche réseau */
        de_reseau(&paquet_recu);
        int expected_before = num_seq; 
        printf("Réception d'un paquet\n");
        /* On verifie qu'il n'y a pas d'erreur */
        printf("Verification de somme de controle...\n");
        if(generer_somme_controle(&paquet_recu) == paquet_recu.somme_ctrl){
            if(paquet_recu.num_seq == num_seq){
                /* paquet, num_seq correct, on renvoie un ACK et on remet vers l'application
                puis on incremente le num_seq */
                printf("On reçoit le paquet %d\n",num_seq);
                dernier_ok = num_seq;
                printf("Somme de controle bonne! On renvoie un ACK\n");
                construire_paquet(&pack,ACK,0,NULL,dernier_ok);
                /* Extraction de données reçues*/
                for(int i = 0; i < paquet_recu.lg_info; i++){
                    message[i] = paquet_recu.info[i];
                }
                /* Remets le données vers la couche application */
                fin = vers_application(message,paquet_recu.lg_info);
                num_seq = inc(num_seq,NUMEROTATION);
                printf("[R] expected after inc = %d\n", num_seq);
            }else{
                //renvoie l'ACK du dernier paquet okay hors séquence
                printf("ACK hors séquence, on renvoie dernier paquet OK %d\n", dernier_ok);
                construire_paquet(&pack,ACK,0,NULL,dernier_ok);
            }

        } else{
            /* Paquet avec erruer, on renvoie l'ACK du dernier paquet reçu sans erreur */
            printf("ACK avec erreur, on renvoie dernier paquet OK%d\n", dernier_ok);
            construire_paquet(&pack,ACK,0,NULL,dernier_ok);
        }
        /* On renvoie un acquittement ACK */
        printf("[R] expected_before=%d expected_after=%d dernier_ok=%d recv(num=%d, chk_ok=%d) -> send ACK(%d)\n",
           expected_before, num_seq, dernier_ok, paquet_recu.num_seq,
           (generer_somme_controle(&paquet_recu) == paquet_recu.somme_ctrl),
           pack.num_seq);
        vers_reseau(&pack);
        
    }
    printf("[TRP] Fin execution protocole transfert de donnees V3 (TDD).\n");
    return 0;
}