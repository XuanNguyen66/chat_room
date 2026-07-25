#include "lib.h"

char *array_client[] = {"hunrry", "humberger"};

void hello_client(int connfd){
    int n, i;
    int found_client = 0;
    char buf[MAXLINE];
    char welcome_home[] = "Welcome to land chat\n";

    write(connfd, welcome_home, strlen(welcome_home));
    
    char new_client[50];

    memset(new_client, 0, sizeof(new_client));
    ssize_t name_clientlen = recv(connfd, new_client, sizeof(new_client) - 1, 0);

    if(name_clientlen < 0){
        perror("ERR");
        return;
    } else if(name_clientlen == 0){
        return;
    }

    size_t index = (strcspn(new_client, "\r\n"));
    new_client[index] = '\0';

    int num_client = sizeof(array_client) / sizeof(array_client[0]); 

    // find client connect mapping with array    
    for(i = 0; i < num_client; i++){
        if(strcmp(new_client, array_client[i]) == 0){
            char buf_wel[256]; 
            snprintf(buf_wel, sizeof(buf_wel), "Welcome to land chat %s\n", new_client);
            send(connfd, buf_wel, strlen(buf_wel), 0);

            // flag = 1 have find client
            found_client = 1;
            break;
        } 
    }

    if (!found_client) {
        char buf_err[256];
        snprintf(buf_err, sizeof(buf_err), "Not find client %s\n", new_client);
        send(connfd, buf_err, strlen(buf_err), 0);
        return;
    }

    while((n = recv(connfd, buf, MAXLINE, 0 )) > 0){
        // write(connfd, buf, strlen(buf));
        send(connfd, buf, n, 0);
    }
}

void sigchld_handler(int sig){
    while (waitpid(-1, 0, WNOHANG) > 0)
    return;
}

int main(int argc, char **argv){
    int listenfd, connfd;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    client_t client;

    if(argc != 2){
        fprintf(stderr, "usage: %s <port>\n", argv[0]);
        exit(0);
    }

    signal(SIGCHLD, sigchld_handler);

    listenfd = opent_listenfd(argv[1]);
    while (1)
    {
        clientlen = sizeof(struct sockaddr_storage);
        connfd = accept(listenfd, (struct sockaddr *)&clientaddr, &clientlen);
        if(fork() == 0){
            close(listenfd);
            hello_client(connfd);
            close(connfd);
            exit(0);
        }
        close(connfd);
    }
    
}