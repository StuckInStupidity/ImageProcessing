#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "ann.h"

#define NB_INPUTS 784
#define NB_HIDDEN 128
#define NB_OUTPUTS 26
#define EPOCHS 10
#define LEARNING_RATE 0.01

static double hidden[NB_HIDDEN]; //kept by forward for backward
static double hidden_weights[NB_HIDDEN][NB_INPUTS];
static double hidden_bias[NB_HIDDEN];
static double output_weights[NB_OUTPUTS][NB_HIDDEN];
static double output_bias[NB_OUTPUTS];
static double probabilities[NB_OUTPUTS];

void surface_to_inputs(SDL_Surface *letter, double inputs[NB_INPUTS]){
	Uint32 *pixels = (Uint32 *)letter->pixels;
	for(int i=0; i<NB_INPUTS; i++){
		Uint8 I = (Uint8)(pixels[i] & 0xFF); //since r=g=b=grey
		inputs[i] = 1.0 - I/255.0; //black letter -> 1, white background -> 0 to have a range and no big things during computations
	}
}

int load_network(const char *data_path){
	FILE *file = fopen(data_path, "rb");
	if(!file) return 0;
	int ok = fread(hidden_weights, sizeof(hidden_weights), 1, file)
		&& fread(hidden_bias, sizeof(hidden_bias), 1, file)
		&& fread(output_weights, sizeof(output_weights), 1, file)
		&& fread(output_bias, sizeof(output_bias), 1, file);
	fclose(file);
	return ok;
}

int forward(double inputs[NB_INPUTS]){
	for(int h=0; h<NB_HIDDEN; h++){
		double sum = hidden_bias[h];
		for(int i=0; i<NB_INPUTS; i++) sum += hidden_weights[h][i] * inputs[i];
		hidden[h] = sum > 0 ? sum : 0; //ReLU
	}
	double max_output = -1e30;
	for(int o=0; o<NB_OUTPUTS; o++){
		probabilities[o] = output_bias[o];
		for(int h=0; h<NB_HIDDEN; h++) probabilities[o] += output_weights[o][h] * hidden[h];
		if(probabilities[o] > max_output) max_output = probabilities[o];
	}
	//softmax
	double total = 0.0;
	for(int o=0; o<NB_OUTPUTS; o++){
		probabilities[o] = exp(probabilities[o] - max_output); //- max to avoid overflow
		total += probabilities[o];
	}
	int best = 0;
	for(int o=0; o<NB_OUTPUTS; o++){
		probabilities[o] /= total;
		if(probabilities[o] > probabilities[best]) best = o;
	}
	return best;
}

static char predict_letter(SDL_Surface *letter, double *confidence){
	double inputs[NB_INPUTS];
	surface_to_inputs(letter, inputs);
	int best = forward(inputs);
	*confidence = probabilities[best];
	return (char)('A' + best);
}

char **identify_letters(Letters *letters, double ***confidences){
	char **rows = malloc(letters->nb_rows * sizeof(char *));
	double **rows_confidence = malloc(letters->nb_rows * sizeof(double *));
	char *characters = malloc((letters->n + letters->nb_rows) * sizeof(char));
	double *all_confidence = malloc(letters->n * sizeof(double));
	int k=0; int c=0;
	for(int r=0; r<letters->nb_rows; r++){
		rows[r] = characters + k;
		rows_confidence[r] = all_confidence + c;
		for(int i=0; i<letters->row_len[r]; i++){
			characters[k++] = predict_letter(letters->inputs[r][i], &all_confidence[c]);
			c++;
		}
		characters[k++] = '\0';
	}
	*confidences = rows_confidence;
	return rows;
}

void free_identified(char **rows, double **confidences){
	free(rows[0]); // since contiguous memory init
	free(rows);
	free(confidences[0]); // since contiguous memory init
	free(confidences);
}