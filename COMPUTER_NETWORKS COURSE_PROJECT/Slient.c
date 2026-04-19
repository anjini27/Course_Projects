#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>//for multithreading
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

void *receiver(void *arg) {
    int sockfd = *((int *)arg);
    char msg[512];

    while (1) {
        int receive = read(sockfd, msg, 512);

        if (receive > 0) {
            msg[receive] = '\0';
            printf("%s", msg);
        } else {
            break;
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {

    int sockfd, portno;
    struct sockaddr_in serv_addr;
    struct hostent *server;//hostent structure is defined in <netdb.h>

    char buffer[512], name[50];

    portno = atoi(argv[2]);

    sockfd = socket(AF_INET, SOCK_STREAM, 0);// creates tcp connections endpoint 
      // it returns a pointer to a struct hostent, which contains the host information
    server = gethostbyname(argv[1]);

    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    // copy a specified number of bytes from a source memory area to a destination
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(portno);
// connect send a connection request to the server
    connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

    
    printf("Name: ");
    fgets(name, 50, stdin);// send msg to server 
    name[strcspn(name, "\n")] = 0;

    write(sockfd, name, strlen(name));// send data to server 

    pthread_t recv_thread;
    pthread_create(&recv_thread, NULL, receiver, &sockfd);

    while (fgets(buffer, 512, stdin) != NULL) {
        write(sockfd, buffer, strlen(buffer));

        if (strncmp(buffer, "exit", 4) == 0)
            break;
    }

    close(sockfd);
}