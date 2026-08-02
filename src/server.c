#include "lib.h"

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

    session_table *session = mmap(NULL, sizeof(session_table) , PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if(session == MAP_FAILED){
        perror("Allocate memory failed");
        exit(1);
    }

    if(sem_init(&session->mutex, 1, 1) < 0){
        perror("Initinial semaphore failed");
        exit(1);
    }

    memset(session->session_client, 0, sizeof(session->session_client));

    for (int i = 0; i < MAXCLIENT; i++) {
        if (pipe(notify_pipes[i]) < 0) {
            perror("Pipe failed");
            exit(1);
        }
    }

    while (1)
    {
        clientlen = sizeof(struct sockaddr_storage);
        connfd = accept(listenfd, (struct sockaddr *)&clientaddr, &clientlen);
        if(fork() == 0){
            close(listenfd);
            hello_client(connfd,session);
            close(connfd);
            exit(0);
        }
        close(connfd);
    }
    
}