/* Host reader for tightly packed 128x128 gray frames. No images are saved. */
#include "photo.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>

int main(void) {
    enum { W=128, N=W*W };
    uint8_t bytes[N];
    static double pixels[N];
    double linear[256];
    for(int i=0;i<256;i++) linear[i]=pow(i/255.,2.2);
    ManualFocus state={0};
    puts("frame,sharpness,peak,relative");
    for(unsigned frame=1;;frame++) {
        size_t read=fread(bytes,1,N,stdin);
        if (!read && feof(stdin) && frame>1) return 0;
        if(read!=N) return 1;
        for(int i=0;i<N;i++) pixels[i]=linear[bytes[i]];
        double score=focus_score(&state,pixels,W,W,0);
        printf("%u,%.8f,%.8f,%.5f\n",frame,score,state.peak,state.peak?score/state.peak:0);
        fflush(stdout);
    }
}
