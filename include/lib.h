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

#define MAXLINE 200
#define LISTENQ 1024
#define RIO_BUFSIZE 8192

typedef struct {
    int rio_fd;
    int rio_cnt;
    char *rio_bufptr;
    char rio_buf[RIO_BUFSIZE];
} rio_t;

typedef struct {
    int maxfd;
    fd_set read_set;
    fd_set ready_set;
    int nready;
    int maxi;
    int clientfd[FD_SETSIZE];
    rio_t clientrio[FD_SETSIZE];
} pool;

int opent_clientfd(char *hostname, char *port);

ssize_t rio_readlineb(rio_t *rp, void *usrbuf, size_t maxlen);
void rio_readinitb(rio_t *rp, int fd);
ssize_t rio_writen(int fd, void *usrbuf, size_t n);
int opent_listenfd(char *port);
void init_pool(int listenfd, pool *p);

#endif