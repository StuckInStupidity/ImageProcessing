#ifndef SOLVER_H
#define SOLVER_H

typedef struct {
	int x0;
	int y0;
	int x1;
	int y1;
} Pos;

int find_words(int m, int n, char **grid, char **words, int nwords, Pos *out);

#endif