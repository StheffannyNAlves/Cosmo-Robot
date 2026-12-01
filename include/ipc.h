#ifndef COSMO_IPC_H
#define COSMO_IPC_H

#include <stddef.h>

#define IPC_MAX_MESSAGE 1024

int ipc_init(const char *path);

int ipc_receive(int fd,char *buffer, size_t capacity);

void ipc_close(int fd, const char *path);

#endif
