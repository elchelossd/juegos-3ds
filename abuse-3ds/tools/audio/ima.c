// PCM estereo 16 bits (stdin) -> .abm (stdout): "ABM1", u32 muestras, s16 pred[2], u8 idx[2], u8[2] 0,
// y un byte por muestra (4 bits izquierda, 4 derecha). pred/idx son el estado al volver a empezar.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int st[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int it[8]={-1,-1,-1,-1,2,4,6,8};
static int p[2],x[2];
static int enc(int c,int s){int d=s-p[c],n=0,q=st[x[c]],v=q>>3;if(d<0){n=8;d=-d;}
	if(d>=q){n|=4;d-=q;v+=q;} if(d>=q>>1){n|=2;d-=q>>1;v+=q>>1;} if(d>=q>>2){n|=1;v+=q>>2;}
	int r=p[c]+((n&8)?-v:v);p[c]=r>32767?32767:r<-32768?-32768:r;r=x[c]+it[n&7];x[c]=r<0?0:r>88?88:r;return n;}
int main(void){size_t cap=1<<26,n=0,k;int16_t*b=malloc(cap);while((k=fread((char*)b+n,1,cap-n,stdin))>0)n+=k;uint32_t f=n/4;uint8_t*o=malloc(f);
	uint8_t h[16]="ABM1";memcpy(h+4,&f,4);
	for(int pass=0;pass<2;pass++){if(pass){int16_t q[2]={p[0],p[1]};memcpy(h+8,q,4);h[12]=x[0];h[13]=x[1];}
		for(uint32_t i=0;i<f;i++){int l=enc(0,b[2*i]);o[i]=l|enc(1,b[2*i+1])<<4;}}
	fwrite(h,1,16,stdout);fwrite(o,1,f,stdout);return 0;}
