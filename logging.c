#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <mqueue.h>
#include <signal.h>
#include "logging.h"

static FILE *log_file = NULL;
static mqd_t mq_fd = (mqd_t)-1;
static char mq_name_global[256];
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;


void init_logging(const char *filename, const char *mq_name) {
    signal(SIGPIPE, SIG_IGN);

    if (mq_name) {
        strncpy(mq_name_global, mq_name, sizeof(mq_name_global)-1);
        mq_name_global[sizeof(mq_name_global)-1] = '\0';
    } else {
        mq_name_global[0] = '\0';
    }

    if (filename) {
        log_file = fopen(filename, "a");
        if (!log_file) {
            perror("Error opening the log file");
            pthread_mutex_destroy(&log_mutex);
            exit(EXIT_FAILURE);
        }
        fflush(log_file);
    }

    if (mq_name_global[0] != '\0') {
        struct mq_attr attr = {0};
        attr.mq_flags = 0;
        attr.mq_maxmsg = 10;
        attr.mq_msgsize = 1024;
        attr.mq_curmsgs = 0;

        mq_fd = mq_open(mq_name_global, O_WRONLY | O_CREAT | O_NONBLOCK, 0666, &attr);
        if (mq_fd == (mqd_t)-1) {
            perror("Error opening the message queue");
            if (log_file) fclose(log_file);
            pthread_mutex_destroy(&log_mutex);
            exit(EXIT_FAILURE);
        }
    }
}

void write_log(const char *message) {
    if (!log_file) return;

    pthread_mutex_lock(&log_mutex);
    
    fprintf(log_file, "%s", message);
    fflush(log_file);
    
    pthread_mutex_unlock(&log_mutex);
}

void write_mq_binary(const void *data, size_t data_size) {
    if (data == NULL || data_size == 0) return;

    pthread_mutex_lock(&log_mutex);

    if (mq_fd != (mqd_t)-1) {
        if (data_size > 1024) data_size = 1024;
        if (mq_send(mq_fd, (const char *)data, data_size, 0) == -1) {
            if (errno != EAGAIN) {
                perror("Error sending msg to the queue");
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

    if (mq_fd != (mqd_t)-1) {
        mq_close(mq_fd);
        // mq_unlink(mq_name_global);
        mq_fd = (mqd_t)-1;
    }

    pthread_mutex_unlock(&log_mutex);
    pthread_mutex_destroy(&log_mutex);
}
