/* Host-only replay. Each CSV line is elapsed_ms,error,confidence. */
#include "photo.h"
#include <stdio.h>
#include <math.h>

int main(void) {
    Focus state={0};
    unsigned frames=0, tracks=0, reversals=0, searches=0;
    unsigned long long time=0,first=0;
    int last=0;
    char line[256];
    while (fgets(line,sizeof line,stdin)) {
        double error,confidence;
        int ms;
        char extra;
        if (sscanf(line,"%d,%lf,%lf %c",&ms,&error,&confidence,&extra)!=3 ||
            ms<=0 || ms>60000 || !isfinite(error) ||
            !(confidence>=0 && confidence<=1)) {
            fprintf(stderr,"Invalid sample on line %u\n",frames+1);
            return 2;
        }
        frames++;
        time+=ms;
        Action a=focus_step(&state,error,confidence,(unsigned)ms);
        if (a==TRACK) {
            if (!tracks++) first=time;
            int dir=error<0?-1:1;
            if (last && last!=dir) reversals++;
            last=dir;
        } else if (a==REACQUIRE) {
            searches++;
            last=0;
        }
    }
    if (!frames || ferror(stdin)) return 2;
    printf("%u,%u,%u,%u,%llu\n",frames,tracks,reversals,searches,first);
    return 0;
}
