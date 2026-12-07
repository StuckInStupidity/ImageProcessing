#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "detection.h"
#include "rotate.h"

#define BUCKET 5

SDL_Surface *manRotate(SDL_Surface *image, double angle){
	SDL_Surface *ans = SDL_CreateRGBSurfaceWithFormat(0,image->w,image->h,32,PF);
	Uint32 *pixels = (Uint32 *)image->pixels;
	Uint32 *pixou = (Uint32 *)ans->pixels;
	double radian = angle*M_PI/180.0;
	double c = cos(radian);
	double s = sin(radian);
	double cx = (image->w-1.0)/2.0, cy = (image->h-1.0)/2.0;
	for(int i=0;i<image->h;i++){
		for(int j=0;j<image->w;j++){
			double dx=j-cx, dy=i-cy;
			int py=(int)round(cy+dy*c+dx*s);
			int px=(int)round(cx-dy*s+dx*c);
			if(py<0||py>=image->h||px<0||px>=image->w) pixou[i*image->w+j]=0xFFFFFFFF;
			else pixou[i*image->w+j]=pixels[py*image->w+px];
		}
	}
	return ans;
}

double autoRotate(SDL_Surface *image){
	SDL_Surface *detecting = SDL_CreateRGBSurfaceWithFormat(0,image->w,image->h,32,PF);
	SDL_BlitSurface(image, NULL, detecting, NULL);
	SDL_Rect all = {0, 0, image->w, image->h};
	Letters l = find_letters(detecting, image, NULL, all);
	int size = (image->h+2*image->w)/BUCKET +2;
	int *buckets = malloc(size*sizeof(int));
	double best = 0; ull best_cnt = 0;
	for(double angle = -45; angle <= 45; angle += 0.5){
		double c = cos(angle*M_PI/180);
		double s = sin(angle*M_PI/180);
		memset(buckets,0,size*sizeof(int));
		for(int i=0; i<l.n; i++) {
			int index = (int)((l.cy[0][i]*c - l.cx[0][i]*s + image->w) / BUCKET); //
			buckets[index]++;
		}
		/* Other way : find_letters stores every center in one malloc of n ints, with the rows placed one after another.
		l.cx[r] is just a pointer to where row r starts in that block
		So l.cx[r][k] is the same cell as l.cx[0][offset_r + k], where offset_r is the total length of rows 0 to r−1
		The [r][k] loop goes through every row and every letter of each row, so it covers exactly n cells in order
		The [0][i] loop covers the same n cells in the same order, starting from the beginning of the block
		for(int r=0; r<l.nb_rows; r++){
			for(int k=0; k<l.row_len[r]; k++){
				int index = (int)((l.cy[r][k]*c - l.cx[r][k]*s + image->w) / BUCKET);
				buckets[index]++;
			}
		}*/
		ull cnt = 0;
		for(int i=0; i<size; i++) cnt+=(ull)buckets[i]*buckets[i];
		if(cnt > best_cnt){
			best_cnt = cnt;
			best = angle;
		}
	}
	free(buckets);free_letters(&l);SDL_FreeSurface(detecting);
	return best;
}
