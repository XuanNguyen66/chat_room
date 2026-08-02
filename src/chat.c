#include "lib.h"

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

            char event_trigger = 'E';
            write(notify_pipes[i][1], &event_trigger, 1);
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
            if (strlen(session->msg_store[i].text) > 0) {
                *out_msg = session->msg_store[i];
                session->msg_store[i].text[0] = '\0'; 
                has_msg = 1;
            }
            break;
        }
    }
    V(&session->mutex);

    return has_msg;
}