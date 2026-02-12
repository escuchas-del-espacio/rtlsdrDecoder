#ifndef LOGGING_H
#define LOGGING_H

// Funciones para logging (texto) y FIFO (binario)
void init_logging(const char *filename, const char *fifo_name);
void write_log(const char *message);
void write_fifo_binary(const void *data, size_t data_size);
void close_logging(void);

// Estructura para datos binarios (ejemplo)
#pragma pack(push, 1)
typedef struct {
    uint64_t timestamp;
    uint32_t frequency;
    float freq_offset;
    int16_t score;
    char message[128]; // Mensaje como texto en binario
} ft8_binary_data_t;
#pragma pack(pop)

#endif
