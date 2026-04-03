/*********************************************************************
* proto_tdd_v4 - récepteur                                           *
* TRANSFERT DE DONNEES  v4                                           *
*                                                                    *
* Protocole Selective Repeat                                         *
* Jefrey SANCHEZ REYES - Univ. de Toulouse III-Paul Sabatier         *
**********************************************************************/
/*
#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"
#include "stdlib.h"
#include "unistd.h"
#define NUMEROTATION 16

/* =============================== */
/* Programme principal - récepteur */
/* =============================== */
/*int main (int argc, char* argv[]){
    //Données 
    unsigned char message[MAX_INFO]; //Message de l'application
    paquet_t buffer[NUMEROTATION]; //Buffer des aquets reçus
    int recus[NUMEROTATION] = {0}; //1 si buffer[seq] contient un paquet validé
    paquet_t paquet;//paquet reçu
    paquet_t pack; //Paquet d'acquittements
    int win_size = 4;
    int fin = 0;// condition d'arret de la boucle
    int borne_inf = 0;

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
    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport V4 côté récepteur.\n");

    //Tant qu'on reçoit des paquets
    while(!fin){
        //on recupere les paquets reçus
        de_reseau(&paquet);
        int s = paquet.num_seq;//numero de sequence temporelle
        printf("Paquet reçu, num_seq=%d\n",s);
        //on verifie que le paquet est sans erreur et est dans la fenetre
        if(paquet.type == DATA && verifier_somme_controle(paquet) && dans_fenetre(borne_inf,s,win_size)){
            printf("Le paquet %d est reçu sans erreur et est dans la fenetre, on envoie un ACK\n",s);
            //construit l'ACK
            construire_paquet(&pack,ACK,0,NULL,s);
            vers_reseau(&pack);
            //si le paquet n'a pas ete reçu on le bufferise
            if(!recus[s]){
                buffer[s] = paquet;
                recus[s] = 1;
                printf("Paquet %d bufferise\n",s);
            }else{
                printf("Paquet %d déjà reçu ACK dupliqué\n",s);
            }
            //on remet a l'application tout ce qui est en ordre
            while(recus[borne_inf]){
                printf("Construction du message...\n");
                //on construit le message pour remettre a l'application
                for(int i = 0; i < buffer[borne_inf].lg_info;i++){
                    message[i] = buffer[borne_inf].info[i];
                }
                printf("On remet le message a l'application\n");
                fin = vers_application(message,buffer[borne_inf].lg_info);
                //on remet a 0  le message qu'on vient de remettre a l'application
                recus[borne_inf] = 0;
                //on incremente la borne inf
                borne_inf = inc(borne_inf,NUMEROTATION);
                printf("Incrementation de borne_inf=%d\n",borne_inf);
            }
        }else{//paquet avec erreur ou hors fenetre
            if(paquet.type == DATA && verifier_somme_controle(paquet)){
                //paquet hors fenetre
                construire_paquet(&pack,ACK,0,NULL,s);
                vers_reseau(&pack);
                printf("Paquet deja reçu et hors sequence ,on renvoie ACK=%d\n",s);
            } else{
                printf("Paquet avec erreur, on l'ignore\n");
            }
        }
    }
    printf("[TRP] Fin execution protocole transfert de donnees V4 (TDD).\n");
    return 0;
}*/
/*********************************************************************
* proto_tdd_v4 - récepteur                                           *
* TRANSFERT DE DONNEES  v4                                           *
*                                                                    *
* Protocole Selective Repeat + Time-Wait                             *
* Jefrey SANCHEZ REYES - Univ. de Toulouse III-Paul Sabatier         *
**********************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"
#include "stdlib.h"
#include "unistd.h"

#define NUMEROTATION 16

/* =============================== */
/* Programme principal - récepteur */
/* =============================== */
int main (int argc, char* argv[]){
    /* Données */
    unsigned char message[MAX_INFO];
    paquet_t buffer[NUMEROTATION];
    int recus[NUMEROTATION] = {0};

    paquet_t paquet;
    paquet_t pack;

    int win_size = 4;
    int fin = 0;
    int borne_inf = 0;

    /* Time-wait */
    const int MAX_TIMEOUT = 5;     // 3..5 recommandé
    const int TIMEWAIT_MS = 200;   // multiple de 50
    int count = 0;
    int timewait = 0;             // 0 = normal, 1 = time-wait actif

    int evt;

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

    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport V4 côté récepteur.\n");

    while(1){

        /* Attend paquet (-1) ou timeout (timer expiré) */
        evt = attendre();

        if(evt == -1){
            /* paquet reçu */
            de_reseau(&paquet);
            int s = paquet.num_seq;

            printf("Paquet reçu, num_seq=%d\n", s);

            /* SR: si DATA valide -> ACK(s) même hors fenêtre */
            if(paquet.type == DATA && verifier_somme_controle(paquet)){
                construire_paquet(&pack, ACK, 0, NULL, s);
                vers_reseau(&pack);
                printf("ACK envoyé: %d\n", s);

                /* Traitement SR seulement si pas fini */
                if(!fin){
                    if(dans_fenetre(borne_inf, s, win_size)){
                        if(!recus[s]){
                            buffer[s] = paquet;
                            recus[s] = 1;
                            printf("Paquet %d bufferise\n", s);
                        } else {
                            printf("Paquet %d déjà reçu (duplicata)\n", s);
                        }

                        while(recus[borne_inf]){
                            for(int i = 0; i < buffer[borne_inf].lg_info; i++){
                                message[i] = buffer[borne_inf].info[i];
                            }
                            fin = vers_application(message, buffer[borne_inf].lg_info);

                            recus[borne_inf] = 0;
                            borne_inf = inc(borne_inf, NUMEROTATION);
                            printf("Incrementation de borne_inf=%d\n", borne_inf);

                            /* Si on vient de finir, on passe en time-wait */
                            if(fin && !timewait){
                                timewait = 1;
                                count = 0;
                                depart_temporisateur(TIMEWAIT_MS); // timer 1
                                printf("Time-wait démarré (%d ms)\n", TIMEWAIT_MS);
                            }
                        }
                    } else {
                        printf("Paquet %d hors fenetre, ignoré (ACK déjà renvoyé)\n", s);
                    }
                } else {
                    /* En time-wait, on ne bufferise plus, on ACK seulement */
                    printf("Time-wait: ACK renvoyé, pas de buffering\n");
                }

                /* En time-wait, paquet reçu => reset compteur + relance timer */
                if(timewait){
                    count = 0;
                    arret_temporisateur();
                    depart_temporisateur(TIMEWAIT_MS);
                }
            } else {
                printf("Paquet avec erreur ou type non DATA, on l'ignore\n");
            }

        } else {
            /* timeout */
            if(timewait){
                count++;
                printf("Time-wait: timeout %d/%d\n", count, MAX_TIMEOUT);
                if(count >= MAX_TIMEOUT){
                    break;
                }
                /* relance le timer pour le prochain timeout */
                depart_temporisateur(TIMEWAIT_MS);
            }
            /* si pas timewait, normalement aucun timer actif donc pas de timeout */
        }
    }

    printf("[TRP] Fin execution protocole transfert de donnees V4 (TDD).\n");
    return 0;
}