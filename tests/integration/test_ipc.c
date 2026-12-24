
#define _POSIX_C_SOURCE 200809L

#include "ipc.h"
// testes independentes
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>

#define CHECK(condition)                              \
    do {                                              \
        if (!(condition)) {                           \
            fprintf(stderr,                           \
                "[FAIL] Linha %d: %s\n",               \
                __LINE__, #condition);                \
            goto cleanup;                             \
        }                                             \
    } while (0)

static ssize_t send_message( int fd, const char *path,const void *data,size_t size)
{
    struct sockaddr_un addr = {0};

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    return sendto(fd,data,size,0,(const struct sockaddr *)&addr,sizeof(addr) );
}

int main(int argc, char *argv[])
{
    if (argc != 2)
        return EXIT_FAILURE;

    int test = atoi(argv[1]);
    int status = EXIT_FAILURE;

    int server = -1;
    int client = -1;

    char directory[] = "/tmp/cosmo-ipc-XXXXXX";

    if (mkdtemp(directory) == NULL) {
        perror("mkdtemp");
        return EXIT_FAILURE;
    }

    char path[108];
    char buffer[IPC_MAX_MESSAGE + 1];
    struct stat info;

    snprintf(path, sizeof(path),
             "%s/control.sock", directory);

    server = ipc_init(path);
    CHECK(server >= 0);

    client = socket( AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);

    CHECK(client >= 0);

    switch (test) {

        case 1:
            CHECK(lstat(path, &info) == 0);
            CHECK(S_ISSOCK(info.st_mode));

            int flags = fcntl(server, F_GETFL);
            CHECK(flags >= 0);
            CHECK(flags & O_NONBLOCK);

            flags = fcntl(server, F_GETFD);
            CHECK(flags >= 0);
            CHECK(flags & FD_CLOEXEC);
            break;

        case 2:
            CHECK(ipc_init(NULL) == -1);
            CHECK(errno == EINVAL);
            break;

        case 3:
            CHECK(ipc_init("") == -1);
            CHECK(errno == EINVAL);
            break;

        case 4: {
            char long_path[109];

            memset(long_path, 'X',
                   sizeof(long_path) - 1);

            long_path[108] = '\0';

            CHECK(ipc_init(long_path) == -1);
            CHECK(errno == EINVAL);
            break;
        }

        case 5: {
            int duplicate = ipc_init(path);

            if (duplicate >= 0)
                close(duplicate);

            CHECK(duplicate == -1);
            CHECK(errno == EADDRINUSE);
            CHECK(lstat(path, &info) == 0);
            break;
        }

        case 6:
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == 0);
            break;

        case 7: {
            const char *msg = "E:FELIZ";

            CHECK(send_message( client, path, msg, strlen(msg)) == 7);

            CHECK(ipc_receive(server, buffer, sizeof(buffer) ) == 7);

            CHECK(strcmp(buffer, msg) == 0);
            break;
        }

        case 8:
            CHECK(send_message(client, path, "", 0) == 0);

            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == -2);
            break;

        case 9: {
            char msg[IPC_MAX_MESSAGE];

            memset(msg, 'A', sizeof(msg));

            CHECK(send_message(client, path, msg, sizeof(msg)) == IPC_MAX_MESSAGE);

            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == IPC_MAX_MESSAGE);

            CHECK(memcmp(buffer, msg, sizeof(msg)) == 0);

            CHECK(buffer[IPC_MAX_MESSAGE] == '\0');
            break;
        }

        case 10: {
            char msg[IPC_MAX_MESSAGE + 1];
            memset(msg, 'X', sizeof(msg));
            CHECK(send_message(client, path, msg, sizeof(msg)) == IPC_MAX_MESSAGE + 1);
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == -2);
            break;
        }

        case 11: {
            const char msg[] = "E:FELIZ\0TESTE";
            CHECK(send_message( client, path, msg, sizeof(msg) - 1) == (ssize_t)(sizeof(msg) - 1));
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == -2);
            break;
        }

        case 12: {
            char small_buffer[4];
            CHECK(send_message(client, path, "E:FELIZ", 7) == 7);
            CHECK(ipc_receive(server,small_buffer,sizeof(small_buffer)) == -2);
            break;
        }

        case 13:
            CHECK(send_message(client, path, "E:FELIZ", 7) == 7);
            CHECK(send_message(client, path, "A:PISCAR", 8) == 8);
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == 7);
            CHECK(strcmp(buffer, "E:FELIZ") == 0);
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == 8);
            CHECK(strcmp(buffer, "A:PISCAR") == 0);
            CHECK(ipc_receive(server, buffer, sizeof(buffer)) == 0);
            break;

        case 14: {
            int old_fd = server;

            ipc_close(server, path);
            server = -1;

            CHECK(lstat(path, &info) == -1);
            CHECK(errno == ENOENT);

            CHECK(fcntl(old_fd, F_GETFD) == -1);
            CHECK(errno == EBADF);
            break;
        }

        case 15:
            ipc_close(server, path);
            server = -1;

            server = ipc_init(path);
            CHECK(server >= 0);
            break;
        
        case 16:
            CHECK(ipc_receive(-1, buffer, sizeof(buffer)) == -1);

            CHECK(errno == EINVAL);
            break;

        case 17:
            CHECK(ipc_receive(server, NULL, sizeof(buffer)) == -1);

            CHECK(errno == EINVAL);
            break;

        case 18:
            CHECK(ipc_receive(server, buffer, 0) == -1);

            CHECK(errno == EINVAL);

            CHECK(ipc_receive(server, buffer, 1) == -1);

            CHECK(errno == EINVAL);
            break;

        case 19: {
            int invalid_socket = open( "/dev/null", O_RDONLY);

            CHECK(invalid_socket >= 0);

            int result = ipc_receive(invalid_socket, buffer,sizeof(buffer));

            int saved_errno = errno;

            close(invalid_socket);

            CHECK(result == -1);
            CHECK(saved_errno == ENOTSOCK);
            break;
        }

        case 20:
            ipc_close(-1, path);

            CHECK(lstat(path, &info) == 0);
            CHECK(S_ISSOCK(info.st_mode));
            CHECK(fcntl(server, F_GETFD) >= 0);
            break;

        case 21: {
            char msg[IPC_MAX_MESSAGE + 1];
            char large_buffer[IPC_MAX_MESSAGE + 2];

            memset(msg, 'X', sizeof(msg));

            CHECK(send_message(client, path, msg, sizeof(msg) ) == (ssize_t)sizeof(msg));

            CHECK(ipc_receive(
                server,
                large_buffer,
                sizeof(large_buffer)
            ) == -2);

            break;
        }

        case 22:
            ipc_close(server, NULL);
            server = -1;

            CHECK(lstat(path, &info) == 0);
            CHECK(unlink(path) == 0);
            break;

        default:
            fprintf(stderr, "Teste desconhecido\n");
            goto cleanup;
    }

    printf("[PASS] IPC-%02d\n", test);
    status = EXIT_SUCCESS;

cleanup:

    if (client >= 0)
        close(client);

    if (server >= 0)
        ipc_close(server, path);

    if (rmdir(directory) == -1) {
        perror("rmdir");
        status = EXIT_FAILURE;
    }

    return status;
}
