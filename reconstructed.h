#ifndef RECONSTRUCTED_H
#define RECONSTRUCTED_H

#include <SDL_ttf.h>
#include "misc.h"
#include "solver.h"

void construct(SDL_Renderer *renderer, int m, int n, int nb_words, int win_h, int win_w, char **grid, Pos *words);

#endif