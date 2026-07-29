#include "lib.h"

char *array_client[] = {"hunrry", "humberger"};

// save message client

int write_msg(char *source_client, char *dest_client, char *text_msg, session_table *session){
    int i;
    int susucess_idx = -1;
    
    P(&session->mutex);
    for (i = 0; i < MAXCLIENT; i++) {
        if (strcmp(session->session_client[i].client_name, dest_client) == 0) {
            snprintf(session->msg_store[i].from, sizeof(session->msg_store[i].from), "%s", source_client);
            snprintf(session->msg_store[i].to, sizeof(session->msg_store[i].to), "%s", dest_client);
            snprintf(session->msg_store[i].text, sizeof(session->msg_store[i].text), "%s", text_msg);
            
            susucess_idx = 0;
            break;
        }
    }
    V(&session->mutex);
    return susucess_idx;
}


int read_message(const char *client_name, message_t *out_msg, session_table *session) {
    int i;
    int has_msg = 0;

    P(&session->mutex);

    for (i = 0; i < MAXCLIENT; i++) {
        if (strcmp(session->session_client[i].client_name, client_name) == 0) {
            // Kiểm tra xem slot này có tin nhắn chưa đọc hay không
            if (strlen(session->msg_store[i].text) > 0) {
                *out_msg = session->msg_store[i];
                // Xóa bớt tin nhắn sau khi đã đọc (tùy nhu cầu)
                session->msg_store[i].text[0] = '\0'; 
                has_msg = 1;
            }
            break;
        }
    }
    V(&session->mutex);

    return has_msg;
}

void hello_client(int connfd, session_table *session){
    int n, i;
    int found_client = 0;
    int client_idx = -1;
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

            // index client at share memory
            client_idx = i;

            break;
        } 
    }

    if (!found_client) {
        char buf_err[256];
        snprintf(buf_err, sizeof(buf_err), "Not find client %s\n", new_client);
        send(connfd, buf_err, strlen(buf_err), 0);
        return;
    }

    // init client
    P(&session->mutex);
    snprintf(session->session_client[client_idx].client_name, sizeof(session->session_client[client_idx].client_name), "%s", new_client);
    memset(&session->msg_store[client_idx], 0, sizeof(message_t));
    V(&session->mutex);

    while((n = recv(connfd, buf, MAXLINE - 1, 0 )) > 0){
        buf[n] = '\0';
        buf[strcspn(buf, "\r\n")] = '\0';

        if (strncmp(buf, "MSG|", 4) == 0) {
            char dest[50], text[MAXLINE];
            if (sscanf(buf + 4, "%49[^|]|%511[^\n]", dest, text) == 2) {
                if (write_msg(new_client, dest, text, session) == 0) {
                    char ack[] = "[SERVER] Message saved to shared memory!\n";
                    send(connfd, ack, strlen(ack), 0);
                } else {
                    char err[] = "[SERVER] Destination client not connected or not found.\n";
                    send(connfd, err, strlen(err), 0);
                }
            }
        }
        // // write(connfd, buf, strlen(buf));
        // send(connfd, buf, n, 0);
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