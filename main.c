#include "misc.h"
#include "processing.h"
#include "rotate.h"
#include "detection.h"
#include "ann.h"
#include "solver.h"
#include "reconstructed.h"
#include "train.h"
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define GENERATE_TRAINING "python make_training.py C:\\Windows\\Fonts 6"

double now_ms(){
    return (double)SDL_GetPerformanceCounter()*1000.0/SDL_GetPerformanceFrequency();
}

void help(){
	printf("\n*********************************************\n");
	printf("Usage : main.exe image.png predica\n");
	printf("\tpredica : with -> apply median filter\n");
	printf("\tpredica is OPTIONAL\n\n");
	printf("Or another usage : main.exe train\n");
	printf("*********************************************\n\n");
}

int main(int argc, char *argv[]){

	help();

	double cnt0=0, cnt1=0;
	cnt0 = now_ms();
	
	if(argc==2 && strcmp(argv[1],"train")==0){
		printf("%s\n", GENERATE_TRAINING);
		fflush(stdout);
		if(system(GENERATE_TRAINING) != 0) fprintf(stderr, "warning : make_training.py failed\n");
		if(!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)){
			fprintf(stderr, "%s\n", IMG_GetError());
			return 1;
		}
		//cnt0 = now_ms();
		train_network("training", "data.bin");
		//cnt1 = now_ms();
		IMG_Quit();
		return 0;
	}
	
	if(argc<2 || argc>3){
		fprintf(stderr, "************\n");
		fprintf(stderr, "error : args\n");
		fprintf(stderr, "************\n\n");
		return 1;
	}

	if(SDL_Init(SDL_INIT_VIDEO)!=0){
		fprintf(stderr, "%s\n", SDL_GetError());
		return 1;
	} if(TTF_Init()!=0){
		fprintf(stderr, "%s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}

	SDL_Rect screen; SDL_GetDisplayUsableBounds(0, &screen);
	int dimension = (screen.w < screen.h ? screen.w : screen.h)*85/100;
	int win_w = dimension, win_h = dimension;
	SDL_Window *window = SDL_CreateWindow("OCR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, win_w, win_h, 0);
	if(!window){fprintf(stderr, "%s\n", SDL_GetError());SDL_Quit();TTF_Quit();return 1;}
	SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, 0);
	if(!renderer){SDL_DestroyWindow(window);fprintf(stderr, "%s\n", SDL_GetError());SDL_Quit();TTF_Quit();return 1;}
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

	int formats = IMG_INIT_PNG | IMG_INIT_JPG;
	int flags = IMG_Init(formats);
	if(!(flags & formats)){
		fprintf(stderr, "%s\n", IMG_GetError());
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		TTF_Quit();
		SDL_Quit();
		return 1;
	}

	SDL_Surface *img = IMG_Load(argv[1]);
	if(!img){
		fprintf(stderr, "%s\n", IMG_GetError());
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		IMG_Quit();
		TTF_Quit();
		SDL_Quit();
		return 1;
	}

	SDL_Surface *f = img;
	img = SDL_ConvertSurfaceFormat(img, PF, 0);
	SDL_FreeSurface(f);
	
	//cnt0 = now_ms();
	greyscaling(img);
	//cnt1 = now_ms();
	IMG_SavePNG(img, "output/greyscaled.png");

	SDL_Surface *new_img = img;
	if(argc==3 && strcmp(argv[2],"with")==0) {
		//cnt0 = now_ms();
		new_img = filtering(img);
		//cnt1 = now_ms();
		IMG_SavePNG(new_img, "output/filtered.png");
		SDL_FreeSurface(img);
	}
	
	//cnt0 = now_ms();
	binarising(new_img);
	//cnt1 = now_ms();
	IMG_SavePNG(new_img, "output/binarised.png");

	SDL_Surface *latest = new_img;
	//cnt0 = now_ms();
	double angle = autoRotate(new_img);
	//cnt1 = now_ms();
	printf("angle detected : %lf\n\n", angle);
	if(fabs(angle) > 0.5){
		//cnt0 = now_ms();
		latest = manRotate(new_img, angle);
		//cnt1 = now_ms();
		IMG_SavePNG(latest, "output/rotated.png");
		SDL_FreeSurface(new_img);
	}

	Letters g = {NULL, NULL, 0};
	Letters w = {NULL, NULL, 0};
	double **grid_confidence;
	double **words_confidence;

	//cnt0 = now_ms();
	detection(latest, &g, &w);
	//cnt1 = now_ms();

	int rectangular = 1;
	for(int r=1; r<g.nb_rows; r++){
		if(g.row_len[r] != g.row_len[0]) rectangular = 0;
	}
	if(!rectangular || !load_network("data.bin")){
		fprintf(stderr, "****************************\n");
		fprintf(stderr, !rectangular ? "error : grid not rectangular\n" : "error : cannot read data.bin\n");
		fprintf(stderr, "****************************\n\n");
		free_letters(&g);free_letters(&w);SDL_FreeSurface(latest);
		SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
		IMG_Quit();TTF_Quit();SDL_Quit();
		return 1;
	}

	//cnt0 = now_ms();
	char **grid = identify_letters(&g, &grid_confidence);
	char **words = identify_letters(&w, &words_confidence);
	//cnt1 = now_ms();

	Pos p[w.nb_rows];
	//cnt0 = now_ms();
	int nb_found = find_words(g.nb_rows, g.row_len[0], grid, words, w.nb_rows, p);
	//cnt1 = now_ms();
	printf("%d/%d words found\n\n", nb_found, w.nb_rows);

	cnt1 = now_ms();
	printf("profiling : %.2f ms\n\n", cnt1 - cnt0);

	construct(renderer, g.nb_rows, g.row_len[0], w.nb_rows, win_h, win_w, grid, p);

	free_identified(grid, grid_confidence);
	free_identified(words, words_confidence);
	free_letters(&g);
	free_letters(&w);
	SDL_FreeSurface(latest);

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	IMG_Quit();
	TTF_Quit();
	SDL_Quit();
	return 0;
}

