#ifndef ANN_H
#define ANN_H

#include "detection.h"

int load_network(const char *data_path);
char **identify_letters(Letters *letters, double ***confidences);
void free_identified(char **rows, double **confidences);

#endif