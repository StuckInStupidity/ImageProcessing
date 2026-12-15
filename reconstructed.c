#include "reconstructed.h"
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define FONT "C:/Windows/Fonts/arialbd.ttf"

#define MARGIN 20
#define SEGMENTS 12
#define T (2*(SEGMENTS+1))

typedef struct {
	int cell;
	int top_left_x;
	int top_left_y;
} Frame;

/*
on creer un contour ex : 
0---1
|   |
3---2
puis on fill
on aurait pu faire ligne par ligne opposé ex:
1 2
 \ \
  4 5
mais : 
Moins de calculs : 26 triangles au lieu de centaines de lignes par mot
Plus rapide : c'est le GPU qui remplit les triangles
Code plus simple : un seul appel à SDL_RenderGeometry

pk on ecris pas ca non plus : 
SDL_Vertex v[T*3];   // 78 sommets
SDL_Vertex centre = {{(x0+x1)/2, (y0+y1)/2}, fill, {0,0}};
for (int k = 0; k < T; k++){
	v[3*k]     = centre;                                    // coin 1
	v[3*k + 1] = (SDL_Vertex){pt[k], fill, {0,0}};          // coin 2
	v[3*k + 2] = (SDL_Vertex){pt[(k+1) % T], fill, {0,0}};  // coin 3
}
SDL_RenderGeometry(renderer, NULL, v, T*3, NULL, 0);
=> pour opti la memoire : 
sans id : 78 sommets × 20 = environ 1 560 octets
avec id : 27 sommets × 20 + 78 numéros × 4 = environ 850 octets
*/

int highlight(SDL_Renderer *renderer, Frame F, Pos p, SDL_Color fill){
	if(p.x0 < 0) return 0;

	float x0 = F.top_left_x + p.x0*F.cell + F.cell/2.0f;
	float y0 = F.top_left_y + p.y0*F.cell + F.cell/2.0f;
	float x1 = F.top_left_x + p.x1*F.cell + F.cell/2.0f;
	float y1 = F.top_left_y + p.y1*F.cell + F.cell/2.0f;
	float radius = F.cell*0.45f;
	float angle = atan2f(y1-y0, x1-x0);
	float PI = (float)M_PI;

	SDL_FPoint pt[T+1];
	for (int k = 0; k <= SEGMENTS; k++){
		float l0 = angle + PI/2 + PI*k/SEGMENTS;
		float l1 = angle - PI/2 + PI*k/SEGMENTS;
		pt[k] = (SDL_FPoint){x0 + radius*cosf(l0), y0 + radius*sinf(l0)};
		pt[SEGMENTS+1+k] = (SDL_FPoint){x1 + radius*cosf(l1), y1 + radius*sinf(l1)};
	}
	pt[T] = pt[0];

	SDL_Vertex v[T+1];
	int corners[T*3];
	for (int k = 0; k < T; k++){
		v[k] = (SDL_Vertex){pt[k], fill, {0,0}};
		corners[3*k] = T;
		corners[3*k + 1] = k;
		corners[3*k + 2] = (k + 1) % T;
	}
	v[T] = (SDL_Vertex){{(x0+x1)/2,(y0+y1)/2}, fill, {0,0}};

	SDL_RenderGeometry(renderer, NULL, v, T+1, corners, T*3);
	SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, 255);
	SDL_RenderDrawLinesF(renderer, pt, T+1);

	return 1;
}

void construct(SDL_Renderer *renderer, int m, int n, int nb_words, int win_h, int win_w, char **grid, Pos *words){

	SDL_Color colors[] = {
	{255, 180, 220, 170}, // rose pastel
	{200, 170, 255, 170}, // violet pastel
	{160, 200, 255, 170}, // bleu pastel
	{170, 230, 170, 170}, // vert pastel
	{255, 240, 150, 170}, // jaune pastel
	{255, 200, 150, 170}, // orange pastel
	{255, 150, 150, 170}, // rouge pastel
	};
	int nb_colors = sizeof(colors)/sizeof(*colors);

	Frame F;
	int cw = (win_w - 2*MARGIN)/n;
	int ch = (win_h - 2*MARGIN)/m;
	F.cell = cw < ch ? cw : ch;
	F.top_left_x = (win_w - n*F.cell)/2;
	F.top_left_y = (win_h - m*F.cell)/2;

	TTF_Font *font = TTF_OpenFont(FONT, F.cell*6/10);
	if(!font){fprintf(stderr, "%s\n", SDL_GetError());return;}
	SDL_Texture *text[26];
	for(int k = 0; k < 26; k++){
		SDL_Surface *s = TTF_RenderGlyph_Blended(font,'A'+ k,(SDL_Color){0,0,0,255});
		text[k] = SDL_CreateTextureFromSurface(renderer, s);
		SDL_FreeSurface(s);
	}

	int running = 1;
	while(running){
		SDL_Event e;
		while(SDL_PollEvent(&e)){
			if(e.type == SDL_QUIT) running = 0; // add a real exploitable quit key
		}

		SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
		SDL_RenderClear(renderer);

		int kk=0;
		for(int k = 0; k < nb_words; k++){
			if(highlight(renderer, F, words[k], colors[kk % nb_colors])) kk++;
		}
		SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
		for (int j = 0; j <= n; j++){
			SDL_RenderDrawLine(renderer, F.top_left_x + j*F.cell, F.top_left_y, F.top_left_x + j*F.cell, F.top_left_y + m*F.cell);
		}
		for (int i = 0; i <= m; i++){
			SDL_RenderDrawLine(renderer, F.top_left_x, F.top_left_y + i*F.cell, F.top_left_x + n*F.cell, F.top_left_y + i*F.cell);
		}
		for (int i = 0; i < m; i++){
			for (int j = 0; j < n; j++){
				int c = (unsigned char)grid[i][j];
				int w, h;
				SDL_QueryTexture(text[c-'A'], NULL, NULL, &w, &h);
				SDL_Rect cell = {F.top_left_x + j*F.cell + (F.cell - w)/2, F.top_left_y + i*F.cell + (F.cell - h)/2, w, h};
				SDL_RenderCopy(renderer, text[c-'A'], NULL, &cell);
			}
		}

		SDL_RenderPresent(renderer);
		SDL_Delay(16);
	}

	for (int k = 0; k < 26; k++) SDL_DestroyTexture(text[k]);
	TTF_CloseFont(font);
}