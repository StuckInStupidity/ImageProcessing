#ifndef ANN_H
#define ANN_H

#include "detection.h"

#define NB_INPUTS (DIMENSION*DIMENSION)
#define NB_HIDDEN 128
#define NB_OUTPUTS 26

extern double hidden[NB_HIDDEN];
extern double hidden_weights[NB_HIDDEN][NB_INPUTS];
extern double hidden_bias[NB_HIDDEN];
extern double output_weights[NB_OUTPUTS][NB_HIDDEN];
extern double output_bias[NB_OUTPUTS];
extern double probabilities[NB_OUTPUTS];

void surface_to_inputs(SDL_Surface *letter, double inputs[NB_INPUTS]);
int forward(double inputs[NB_INPUTS]);

int load_network(const char *data_path);
char **identify_letters(Letters *letters, double ***confidences);
void free_identified(char **rows, double **confidences);

#endif
