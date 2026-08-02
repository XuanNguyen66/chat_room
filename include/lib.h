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

extern char *array_client[2];
extern int notify_pipes[MAXCLIENT][2];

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
void hello_client(int connfd, session_table *session);
int handle_client_login(int connfd, session_table *session, char *client_name_out, int *client_idx_out);
void client_chat_loop(int connfd, session_table *session, char *client_name, int client_idx);
void hello_client(int connfd, session_table *session);
int write_msg(char *source_client, char *dest_client, char *text_msg, session_table *session);
int read_message(const char *client_name, message_t *out_msg, session_table *session);
void P(sem_t *s);
void V(sem_t *s);

#endif