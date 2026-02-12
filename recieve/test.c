// reader.c - Ejemplo de lector del FIFO binario
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#pragma pack(push, 1)
typedef struct {
    uint64_t timestamp;
    uint32_t frequency;
    float freq_offset;
    int16_t score;
    char message[128];
} ft8_binary_data_t;
#pragma pack(pop)

int main() {
    int fd = open("../log.fifo", O_RDONLY);
    if (fd == -1) {
        perror("Error al abrir FIFO");
        return 1;
    }
    
    ft8_binary_data_t data;
    
    while (1) {
        ssize_t bytes = read(fd, &data, sizeof(data));
        if (bytes == sizeof(data)) {
            char time_str[64];
            time_t t = data.timestamp;
            struct tm *tm_info = localtime(&t);
            strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
            
            printf("[%s] Freq: %u Hz, Offset: %.1f Hz, Score: %d, Message: %s\n",
                   time_str, data.frequency, data.freq_offset, data.score, data.message);
            fflush(stdout);
        } else if (bytes == 0) {
            usleep(100000); // 100ms
        } else if (bytes < 0) {
            perror("Error de lectura");
            break;
        }
    }
    
    close(fd);
    return 0;
}
