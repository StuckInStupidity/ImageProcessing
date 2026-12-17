#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "ann.h"
#include "train.h"

#define EPOCHS 10
#define LEARNING_RATE 0.01
#define DECAY 0.8
#define CAP 1024
#define LEN 64

static double random_weight(double range){
	return ((double)rand()/RAND_MAX * 2.0 - 1.0) * range; //He/glorot
}

static void init_network(){
	double hidden_range = sqrt(6.0/NB_INPUTS);
	double output_range = sqrt(6.0/(NB_HIDDEN + NB_OUTPUTS));
	for(int h=0; h<NB_HIDDEN; h++){
		for(int i=0; i<NB_INPUTS; i++) hidden_weights[h][i] = random_weight(hidden_range);
		hidden_bias[h] = 0.0;
	}
	for(int o=0; o<NB_OUTPUTS; o++){
		for(int h=0; h<NB_HIDDEN; h++) output_weights[o][h] = random_weight(output_range);
		output_bias[o] = 0.0;
	}
}

static void backward(double inputs[NB_INPUTS], int label, double learning_rate){
	double output_errors[NB_OUTPUTS];
	double hidden_errors[NB_HIDDEN];
	for(int o=0; o<NB_OUTPUTS; o++) output_errors[o] = probabilities[o] - (o == label); //softmax + cross-entropy
	for(int h=0; h<NB_HIDDEN; h++){
		double sum = 0.0;
		for(int o=0; o<NB_OUTPUTS; o++) sum += output_errors[o] * output_weights[o][h];
		hidden_errors[h] = hidden[h] > 0 ? sum : 0; //ReLU derivative
	}
	for(int o=0; o<NB_OUTPUTS; o++){
		for(int h=0; h<NB_HIDDEN; h++) output_weights[o][h] -= learning_rate * output_errors[o] * hidden[h];
		output_bias[o] -= learning_rate * output_errors[o];
	}
	for(int h=0; h<NB_HIDDEN; h++){
		if(hidden_errors[h] == 0) continue;
		for(int i=0; i<NB_INPUTS; i++) hidden_weights[h][i] -= learning_rate * hidden_errors[h] * inputs[i];
		hidden_bias[h] -= learning_rate * hidden_errors[h];
	}
}

//reads folder/A_0.png, folder/A_1.png, ..., folder/Z_N.png until a file is missing

static int load_training(const char *training_folder, double **all_inputs, int **all_labels){
	int cap = CAP; int nb_images = 0;
	double *inputs = malloc(cap * NB_INPUTS * sizeof(double));
	int *labels = malloc(cap * sizeof(int));
	for(int label=0; label<NB_OUTPUTS; label++){
		for(int index=0; ; index++){
			char name[LEN];
			snprintf(name, sizeof(name), "%s/%c_%d.png", training_folder, 'A' + label, index);
			SDL_Surface *loaded = IMG_Load(name);
			if(!loaded) break;
			SDL_Surface *image = SDL_ConvertSurfaceFormat(loaded, PF, 0);
			SDL_FreeSurface(loaded);
			if(image->w != DIMENSION || image->h != DIMENSION){ //surface_to_inputs reads 28x28 pixels
				SDL_FreeSurface(image);
				continue;
			}
			if(nb_images == cap){
				cap *= 2;
				inputs = realloc(inputs, cap * NB_INPUTS * sizeof(double));
				labels = realloc(labels, cap * sizeof(int));
			}
			surface_to_inputs(image, inputs + nb_images * NB_INPUTS);
			labels[nb_images] = label;
			nb_images++;
			SDL_FreeSurface(image);
		}
	}
	*all_inputs = inputs;
	*all_labels = labels;
	return nb_images;
}

static void save_network(const char *data_path){
	FILE *file = fopen(data_path, "wb");
	fwrite(hidden_weights, sizeof(hidden_weights), 1, file);
	fwrite(hidden_bias, sizeof(hidden_bias), 1, file);
	fwrite(output_weights, sizeof(output_weights), 1, file);
	fwrite(output_bias, sizeof(output_bias), 1, file);
	fclose(file);
}

void train_network(const char *training_folder, const char *data_path){
	double *inputs; int *labels;
	int nb_images = load_training(training_folder, &inputs, &labels);
	printf("training images : %d\n", nb_images);
	if(nb_images == 0){
		fprintf(stderr, "no image in %s (expected %s/A_0.png)\n", training_folder, training_folder);
		free(inputs);
		free(labels);
		return;
	}
	srand(42);
	init_network();
	int *order = malloc(nb_images * sizeof(int));
	for(int i=0; i<nb_images; i++) order[i] = i;
	double learning_rate = LEARNING_RATE;
	for(int epoch=1; epoch<=EPOCHS; epoch++){
		for(int i=nb_images-1; i>0; i--){ //shuffle letters
			int j = rand() % (i + 1);
			int tmp = order[i]; order[i] = order[j]; order[j] = tmp;
		}
		double loss = 0.0; int correct = 0;
		for(int i=0; i<nb_images; i++){
			double *image_inputs = inputs + order[i] * NB_INPUTS;
			int label = labels[order[i]];
			if(forward(image_inputs) == label) correct++;
			loss -= log(probabilities[label] + 1e-12);
			backward(image_inputs, label, learning_rate);
		}
		printf("epoch %d : loss %lf accuracy %.2lf%%\n", epoch, loss/nb_images, 100.0*correct/nb_images);
		learning_rate *= DECAY;
	}
	printf("\n");
	save_network(data_path);
	free(order);
	free(inputs);
	free(labels);
}