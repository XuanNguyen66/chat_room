#ifndef LIB_H
#define LIB_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <wait.h>
#include <signal.h>
#include <sys/select.h>
#include <unistd.h>
#include <netdb.h>
#include <errno.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/stat.h>

#define MAXLINE 200
#define LISTENQ 1024
#define MAXCLIENT 4

typedef struct {
    char from[MAXLINE];
    char to[MAXLINE];
    char text[MAXLINE];
} message_t;

typedef struct {
    char client_name[MAXLINE];
    int connfd;
} client_t;


typedef struct{
    sem_t mutex;
    client_t session_client[MAXCLIENT];
    message_t  msg_store[MAXCLIENT];
} session_table;


int opent_listenfd(char *port);
void P(sem_t *s);
void V(sem_t *s);

#endif