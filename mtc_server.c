#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h>
#include <signal.h>
#include <wait.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "utils.h"
#include "protocol.h"
#include <pthread.h>

int init_sd(int myport);
void do_service(int sd);

static int verbose = 0;

#define PRINT(...)                         \
    do {                                   \
        if (verbose)                       \
            fprintf(stderr, __VA_ARGS__);  \
    } while (0)

# define MAX_CLIENTS 4

struct client {
    char pseudo[PSEUDO_SIZE];
    int socket;
    int actif; //0 inactif 1 actif
};
struct client all_clients[MAX_CLIENTS];
int nb_clients; // nombre de clients connectés
int index_tab; // index pour suivre position des clients dans tableau
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // mutex static


void *body(void *arg){
    struct sockaddr_in c_add;
    socklen_t addrlen;
    int base_sd = (int) arg;
    int sd;
    int current_index; //index du client 

    pthread_mutex_lock(&mutex);
    current_index = index_tab;
    index_tab++;
    pthread_mutex_unlock(&mutex);

    while (1) {
        sd = accept(base_sd, CAST_ADDR(&c_add), &addrlen);
        if (sd < 0){
            SYS_ERR("Accept failed!");
        }
        PRINT("Client connected\n");
        do_service(sd, current_index);
        pthread_mutex_lock(&mutex);
        nb_clients--;
        all_clients[current_index].actif = 0;
        pthread_mutex_unlock(&mutex);
        close(sd);
    }
}


int main(int argc, char *argv[])
{
    struct sockaddr_in c_add;
    int base_sd, curr_sd;
    socklen_t addrlen;
    int myport;
    int err = 0;
    int opt;
    pthread_t tid[MAX_CLIENTS];
    pthread_mutex_init(&mutex, NULL);
    nb_clients = 0;
    index_tab= 0;

    if (argc < 2)
        USR_ERR("usage: server [-v] <port>");

    while ((opt = getopt(argc, argv, "v")) != -1) {
        if (opt == 'v') verbose = 1;
        else USR_ERR("usage: server [-v] <port>");
    }

    if (optind >= argc) USR_ERR("Missing port. Usage: server [-v] <port>");
        
    myport = atoi(argv[optind]);
  
    base_sd = init_sd(myport);

    for (int i=0; i<MAX_CLIENTS; i++){ 
        pthread_create(&tid[i], 0, body, (void *) base_sd);
    }

    while (!err); //while(1)
    close(base_sd);
}


int init_sd(int myport)
{
    struct sockaddr_in my_addr;
    int sd;
    
    bzero(&my_addr, sizeof(struct sockaddr_in));
    my_addr.sin_family = AF_INET;
    my_addr.sin_port = htons(myport);
    my_addr.sin_addr.s_addr = INADDR_ANY;

    PRINT("Preparing socket\n");
    sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd < 0) SYS_ERR("Error in creating socket");
    
    if (bind(sd, CAST_ADDR(&my_addr), sizeof(my_addr)) < 0)
        SYS_ERR("Bind failed!");

    if (listen(sd, 5) < 0)
        SYS_ERR("listen failed!");
    
    PRINT("Server listening on port %d\n", myport);

    return sd;
}

void do_service(int sd, int current_index)
{
    int i, l=1;
    char buffer[MSG_SIZE];

    struct message msg;
    bzero(&msg, sizeof(msg)); // just to avoid writing uninitialized data in the socket
 
    // first read the pseudo
    int r = read(sd, buffer, PSEUDO_SIZE);
    if (r < 0) SYS_ERR("Error in reading from the socket");

    buffer[r] = 0;
    char mypseudo[PSEUDO_SIZE];
    strcpy(mypseudo, buffer);
    PRINT("Received pseudo %s\n", mypseudo);

    pthread_mutex_lock(&mutex);
    strcpy(all_clients[current_index].pseudo, mypseudo);
    all_clients[current_index].socket = sd;
    all_clients[current_index].actif = 1;
    nb_clients++;
    pthread_mutex_unlock(&mutex);

    do {
        l = read(sd, &msg, sizeof(msg));
        if (l == 0) break;
        strcpy(buffer, msg.msg);
        PRINT("Server: received %s\n", buffer);

        i = 0;
        while (buffer[i] != '\0') {
            buffer[i] = toupper(buffer[i]);
            i++;
        }
        PRINT("Server: sending %s\n", buffer);

        strcpy(msg.pseudo, mypseudo);
        strcpy(msg.msg, buffer);
        
        char buf[512];
        pthread_mutex_lock(&mutex);
        struct client client_destinataire; //client qui vas recevoir le message
        sprintf(buf, "<%s>", msg.pseudo);
        strcpy(msg.pseudo, buf);
        int socket_destinataire; // socket du destinataire
        for (int i = 0; i<MAX_CLIENTS; i++){
            client_destinataire = all_clients[i];
            socket_destinataire = client_destinataire.socket;
            //sd = socket_destinataire;
            if (client_destinataire.actif == 1){
                write(socket_destinataire, &msg, sizeof(msg));
            }
        }
        pthread_mutex_unlock(&mutex);
    } while (1);
}

