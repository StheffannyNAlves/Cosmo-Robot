
#include "ipc.h"

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int ipc_init(const char *path)
{
    struct sockaddr_un addr = {0};

    if (path == NULL ||
        path[0] == '\0' ||
        strlen(path) >= sizeof(addr.sun_path)) {

        errno = EINVAL;
        return -1;
    }

    int fd = socket(
        AF_UNIX,
        SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
        0
    );

    if (fd == -1)
        return -1;

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (bind(fd,
             (const struct sockaddr *)&addr,
             sizeof(addr)) == -1) {

        int saved_errno = errno;

        close(fd);
        errno = saved_errno;

        return -1;
    }

    return fd;
}

int ipc_receive(int fd, char *buffer, size_t capacity)
{
    if (fd < 0 || buffer == NULL || capacity < 2) {
        errno = EINVAL;
        return -1;
    }

    ssize_t n = recv(
        fd,
        buffer,
        capacity - 1,
        MSG_TRUNC
    );

    if (n < 0) {
        if (errno == EAGAIN ||
            errno == EWOULDBLOCK ||
            errno == EINTR) {

            return 0;
        }

        return -1;
    }

    if (n == 0 ||
        (size_t)n >= capacity ||
        (size_t)n > IPC_MAX_MESSAGE) {

        return -2;
    }

    if (memchr(buffer, '\0', (size_t)n) != NULL)
        return -2;

    buffer[n] = '\0';

    return (int)n;
}

void ipc_close(int fd, const char *path)
{
    if (fd < 0)
        return;

    close(fd);

    if (path != NULL)
        unlink(path);
}
