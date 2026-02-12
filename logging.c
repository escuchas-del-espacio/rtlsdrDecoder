#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include "logging.h"

static FILE *log_file = NULL;
static int fifo_fd = -1;
static char fifo_name_global[256];
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void init_logging(const char *filename, const char *fifo_name) {
    signal(SIGPIPE, SIG_IGN);
    
    if (fifo_name) {
        strncpy(fifo_name_global, fifo_name, sizeof(fifo_name_global)-1);
        fifo_name_global[sizeof(fifo_name_global)-1] = '\0';
    } else {
        fifo_name_global[0] = '\0';
    }

    if (pthread_mutex_init(&log_mutex, NULL) != 0) {
        perror("Error al inicializar mutex de logging");
        exit(EXIT_FAILURE);
    }

    if (filename) {
        log_file = fopen(filename, "a");
        if (!log_file) {
            perror("Error al abrir archivo de log");
            pthread_mutex_destroy(&log_mutex);
            exit(EXIT_FAILURE);
        }
        fflush(log_file);
    }

    if (fifo_name && fifo_name[0] != '\0') {
        if (mkfifo(fifo_name, 0666) == -1 && errno != EEXIST) {
            perror("Error al crear FIFO");
            if (log_file) fclose(log_file);
            pthread_mutex_destroy(&log_mutex);
            exit(EXIT_FAILURE);
        }

        fifo_fd = open(fifo_name, O_WRONLY | O_NONBLOCK);
        if (fifo_fd == -1 && errno != ENXIO) {
            perror("Error al abrir FIFO");
            if (log_file) fclose(log_file);
            pthread_mutex_destroy(&log_mutex);
            exit(EXIT_FAILURE);
        }
    }
}

static void try_reconnect_fifo(void) {
    if (fifo_fd != -1 || fifo_name_global[0] == '\0') return;

    fifo_fd = open(fifo_name_global, O_WRONLY | O_NONBLOCK);
    if (fifo_fd == -1 && errno != ENXIO) {
        perror("Error reopening the FIFO");
        fifo_fd = -1;
    }
}

void write_log(const char *message) {
    if (!log_file) return;

    pthread_mutex_lock(&log_mutex);
    
    fprintf(log_file, "%s", message);
    fflush(log_file);
    
    pthread_mutex_unlock(&log_mutex);
}

void write_fifo_binary(const void *data, size_t data_size) {
    if (data == NULL || data_size == 0) return;

    pthread_mutex_lock(&log_mutex);

    if (fifo_fd == -1 && fifo_name_global[0] != '\0') {
        fifo_fd = open(fifo_name_global, O_WRONLY | O_NONBLOCK);
        if (fifo_fd == -1) {
            pthread_mutex_unlock(&log_mutex);
            return;
        }
    }

    if (fifo_fd != -1) {
        const uint8_t *ptr = (const uint8_t *)data;
        size_t remaining = data_size;

        while (remaining > 0) {
            ssize_t written = write(fifo_fd, ptr, remaining);
            if (written > 0) {
                ptr += written;
                remaining -= written;
            } else if (written == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                } else if (errno == EPIPE) {
                    close(fifo_fd);
                    fifo_fd = -1;
                    break;
                } else {
                    perror("Error writting to the FIFO");
                    close(fifo_fd);
                    fifo_fd = -1;
                    break;
                }
            }
        }
    }

    pthread_mutex_unlock(&log_mutex);
}

void close_logging(void) {
    pthread_mutex_lock(&log_mutex);
    
    if (log_file) {
        fclose(log_file);
        log_file = NULL;
    }
    
    if (fifo_fd != -1) {
        close(fifo_fd);
        fifo_fd = -1;
    }
    
    pthread_mutex_unlock(&log_mutex);
    pthread_mutex_destroy(&log_mutex);
}
