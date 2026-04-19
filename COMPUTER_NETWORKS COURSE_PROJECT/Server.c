#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>

#define MAX_CLIENTS 10

typedef struct {
    int sock;
    char name[50];
} client_t;

client_t clients[MAX_CLIENTS];
int count = 0;

pthread_mutex_t lock;

void broadcast(char *msg, int sender_sock, char *sender_name) {
    char message[300];
    sprintf(message, "%s: %s", sender_name, msg);

    pthread_mutex_lock(&lock);

    for (int i = 0; i < count; i++) {
        if (clients[i].sock != sender_sock) {
            write(clients[i].sock, message, strlen(message));
        }
    }

    pthread_mutex_unlock(&lock);
}

void private_message(char *msg, char *sender_name, char *target_name) {
    char message[300];
    sprintf(message, "[Private] %s: %s\n", sender_name, msg);

    pthread_mutex_lock(&lock);

    for (int i = 0; i < count; i++) {
        if (strcmp(clients[i].name, target_name) == 0) // simple linear search by name 
         {
            write(clients[i].sock, message, strlen(message));
            pthread_mutex_unlock(&lock);
            return;// exit after sending 
        }
    }

    pthread_mutex_unlock(&lock);//Multiple threads access clients[] at same time
}

void *handle_client(void *arg) {
    int sock = *(int *)arg;
    free(arg);

    char buffer[256];
    char sender_name[50];
// retrive client name using socket 
    pthread_mutex_lock(&lock);
    for (int i = 0; i < count; i++) {
        if (clients[i].sock == sock) {
            strcpy(sender_name, clients[i].name);
            break;
        }
    }
    pthread_mutex_unlock(&lock);

    while (1) {
        bzero(buffer, 256);// clear buffer
        int n = read(sock, buffer, 255);// read msg from clients

        if (n <= 0) {
            printf("%s disconnected\n", sender_name);

            char leave_msg[100];
            sprintf(leave_msg, "%s left the chat\n", sender_name);

            pthread_mutex_lock(&lock);
// information about leaving client 
            for (int i = 0; i < count; i++) {
                if (clients[i].sock != sock) {
                    write(clients[i].sock, leave_msg, strlen(leave_msg));
                }
            }
  // removeing client from list  
            for (int i = 0; i < count; i++) {
                if (clients[i].sock == sock) {
                    for (int j = i; j < count - 1; j++) {
                        clients[j] = clients[j + 1];
                    }
                    count--;
                    break;
                }
            }

            pthread_mutex_unlock(&lock);

            close(sock);
            break;
        }

        printf("%s: %s", sender_name, buffer);
// COMMAND: PRIVATE MESSAGE format: @name message
        if (buffer[0] == '@') {
            char target[50], msg[256];
            sscanf(buffer, "@%s %[^\n]", target, msg);
            private_message(msg, sender_name, target);
        }
        //normal msg broadcast
         else {
            broadcast(buffer, sock, sender_name);
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {

    pthread_mutex_init(&lock, NULL);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
// create socket
    struct sockaddr_in serv_addr;
    bzero(&serv_addr, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(atoi(argv[1]));

    bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    listen(sockfd, 5);

    struct sockaddr_in cli_addr;
    int clilen = sizeof(cli_addr);

    while (1) {

        int newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);

        char name[50];
        bzero(name, 50);

        //  receive name from client who joined 
        read(newsockfd, name, 49);
        name[strcspn(name, "\n")] = 0;

        pthread_mutex_lock(&lock);

        clients[count].sock = newsockfd;
        strcpy(clients[count].name, name);

        printf("%s connected\n", name);

        
        char info[200];
        sprintf(info, "Welcome %s!\nUse @name msg for private chat\n", name);
        write(newsockfd, info, strlen(info));

        //  to know the active users to private messaging 
        char list[200] = "Active users: ";
        for (int i = 0; i < count; i++) {
            strcat(list, clients[i].name);
            strcat(list, " ");
        }
        strcat(list, "\n");
        write(newsockfd, list, strlen(list));

    // it is  like notifacation who is joined 
        char join_msg[100];
        sprintf(join_msg, "%s joined the chat\n", name);

        for (int i = 0; i < count; i++) {
            write(clients[i].sock, join_msg, strlen(join_msg));
        }

        count++;

        pthread_mutex_unlock(&lock);

        pthread_t tid;
        int *p = malloc(sizeof(int));
        *p = newsockfd;

        pthread_create(&tid, NULL, handle_client, p);
    }
}