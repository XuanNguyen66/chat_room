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
#include <pthread.h>

#define MAXLINE 200
#define LISTENQ 1024
#define RIO_BUFSIZE 8192

typedef struct {
    char client_name;
} client_t;



int opent_listenfd(char *port);

#endif