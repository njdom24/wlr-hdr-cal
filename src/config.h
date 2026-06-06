#ifndef Config_h
#define Config_h

#include <stdlib.h>
#include <stdbool.h>

extern bool verbose_logging;

#define DEBUG_PRINT(...) do { if (verbose_logging) printf(__VA_ARGS__); } while(0)
#define DEBUG_EPRINT(...) do { if (verbose_logging) fprintf(stderr, __VA_ARGS__); } while(0)

typedef struct {
    char name[64];
    double multiplier;
    size_t lut_len;
    double *input_nits;
    double *output_nits;
} output_config;

extern output_config *cfg;
extern int config_sz;

int config_read(output_config **out);
void config_free(output_config *out);

#endif