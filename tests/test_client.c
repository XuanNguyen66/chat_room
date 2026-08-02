#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include <CUnit/CUError.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include "lib.h"

session_table fake_session;
int fds[2]; 

static int init_login_suite() {
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0) {
        perror("socketpair failed");
        return -1;
    }
    
    sem_init(&fake_session.mutex, 0, 1);
    memset(fake_session.session_client, 0, sizeof(fake_session.session_client));
    return 0;
}

static int clean_login_suite() {
    close(fds[0]);
    close(fds[1]);
    sem_destroy(&fake_session.mutex);
    return 0;
}

// ================= TEST CASES =================
static void test_login_success(void) {
    char name_out[50] = {0};
    int idx_out = -1;

    char *mock_input = "hunrry\r\n";
    write(fds[1], mock_input, strlen(mock_input));

    int result = handle_client_login(fds[0], &fake_session, name_out, &idx_out);

    CU_ASSERT_EQUAL(result, 0);
    CU_ASSERT_STRING_EQUAL(name_out, "hunrry");
    CU_ASSERT_EQUAL(idx_out, 0);
    CU_ASSERT_STRING_EQUAL(fake_session.session_client[0].client_name, "hunrry");

    char buffer[256];
    read(fds[1], buffer, sizeof(buffer));
}

static void test_login_user_not_found(void) {
    char name_out[50] = {0};
    int idx_out = -1;

    char *mock_input = "hacker\r\n";
    write(fds[1], mock_input, strlen(mock_input));

    int result = handle_client_login(fds[0], &fake_session, name_out, &idx_out);

    CU_ASSERT_EQUAL(result, -1);
    
    char server_response[256] = {0};
    read(fds[1], server_response, sizeof(server_response));
    CU_ASSERT_PTR_NOT_NULL(strstr(server_response, "Not find client hacker"));
}

static void test_login_empty_input(void) {
    char name_out[50] = {0};
    int idx_out = -1;

    char *mock_input = "\r\n";
    write(fds[1], mock_input, strlen(mock_input));

    int result = handle_client_login(fds[0], &fake_session, name_out, &idx_out);

    CU_ASSERT_EQUAL(result, -1);
    
    char buffer[256];
    read(fds[1], buffer, sizeof(buffer));
}

static bool addLoginSuite() {
    CU_pSuite suite = CU_add_suite("login_utils", init_login_suite, clean_login_suite);
    if (!suite) {
        return false;
    }

    if (CU_ADD_TEST(suite, test_login_success) == NULL) return false;
    if (CU_ADD_TEST(suite, test_login_user_not_found) == NULL) return false;
    if (CU_ADD_TEST(suite, test_login_empty_input) == NULL) return false;

    return true;
}

int main() {
    int failures = 0;

    // Init registry
    if (CUE_SUCCESS != CU_initialize_registry()) {
        fprintf(stderr, "Failed to initialize registry: %s\n", CU_get_error_msg());
        goto done;
    }
    if (!addLoginSuite()) {
        fprintf(stderr, "Failed to add login test suite: %s\n", CU_get_error_msg());
        goto cleanup;
    }
    
    // Run test suites
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    
    // Cleanup
    failures = CU_get_number_of_failures();

cleanup:
    CU_cleanup_registry();

done:
    return failures ? EXIT_FAILURE : CU_get_error();
}