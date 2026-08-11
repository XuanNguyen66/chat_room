#include "lib.h"

int handle_client_login(int connfd, session_table *session, char *client_name_out, int *client_idx_out) {
    char welcome_home[] = "Welcome to land chat\n";
    write(connfd, welcome_home, strlen(welcome_home));
    
    char new_client[50];
    memset(new_client, 0, sizeof(new_client));
    ssize_t name_clientlen = recv(connfd, new_client, sizeof(new_client) - 1, 0);

    if (name_clientlen <= 0) {
        if (name_clientlen < 0) perror("ERR");
        return -1;
    }

    size_t index = strcspn(new_client, "\r\n");
    new_client[index] = '\0';

    int num_client = sizeof(array_client) / sizeof(array_client[0]); 
    int found_client = 0;
    int client_idx = -1;

    for (int i = 0; i < num_client; i++) {
        if (strcmp(new_client, array_client[i]) == 0) {
            char buf_wel[256]; 
            snprintf(buf_wel, sizeof(buf_wel), "Welcome to land chat %s\n", new_client);
            send(connfd, buf_wel, strlen(buf_wel), 0);

            found_client = 1;
            client_idx = i;
            break;
        } 
    }

    if (!found_client) {
        char buf_err[256];
        snprintf(buf_err, sizeof(buf_err), "Not find client %s\n", new_client);
        send(connfd, buf_err, strlen(buf_err), 0);
        return -1;
    }

    P(&session->mutex);
    snprintf(session->session_client[client_idx].client_name, 
             sizeof(session->session_client[client_idx].client_name), "%s", new_client);
    memset(&session->msg_store[client_idx], 0, sizeof(message_t));
    V(&session->mutex);

    strncpy(client_name_out, new_client, 50);
    *client_idx_out = client_idx;

    return 0;
}

void client_chat_loop(int connfd, session_table *session, char *client_name, int client_idx) {
    fd_set read_fds;
    int pipe_read_fd = notify_pipes[client_idx][0];
    int max_fd = (connfd > pipe_read_fd) ? connfd : pipe_read_fd;
    char buf[MAXLINE];
    int n;

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(connfd, &read_fds);       
        FD_SET(pipe_read_fd, &read_fds); 

        int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            perror("select error");
            break;
        }

        if (FD_ISSET(connfd, &read_fds)) {
            n = recv(connfd, buf, MAXLINE - 1, 0);
            if (n <= 0) break; 
            
            buf[n] = '\0';
            buf[strcspn(buf, "\r\n")] = '\0';

            if (strncmp(buf, "MSG|", 4) == 0) {
                char dest[50], text[MAXLINE];
                if (sscanf(buf + 4, "%49[^|]|%511[^\n]", dest, text) == 2) {
                    write_msg(client_name, dest, text, session); 
                }
            }
        }

        if (FD_ISSET(pipe_read_fd, &read_fds)) {
            char dummy;
            read(pipe_read_fd, &dummy, 1);
            
            message_t out_msg;
            if (read_message(client_name, &out_msg, session) == 1) {
                char fwd_msg[sizeof(out_msg.from) + sizeof(out_msg.text) + 64];
                snprintf(fwd_msg, sizeof(fwd_msg), "\n[Message %s]: %s\n", out_msg.from, out_msg.text);
                send(connfd, fwd_msg, strlen(fwd_msg), 0);
            }
        }
    }
}


void hello_client(int connfd, session_table *session) {
    char client_name[50];
    int client_idx = -1;

    if (handle_client_login(connfd, session, client_name, &client_idx) == 0) {

        for(int i = 0; i < MAXCLIENT; i++){
            if(i == client_idx){
                close(notify_pipes[i][1]);
            } else{
                close(notify_pipes[i][0]);
            }
        }

        client_chat_loop(connfd, session, client_name, client_idx);
    }
}