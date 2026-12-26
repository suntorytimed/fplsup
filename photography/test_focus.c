#include "photo.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    Focus s={0};
    assert(focus_step(&s,.2,.9,33)==HOLD);
    assert(focus_step(&s,8,.95,33)==HOLD);
    assert(focus_step(&s,.1,.9,33)==HOLD);
    for(int i=0;i<120;i++)
        assert(focus_step(&s,i%2?2:-2,.6,33)==HOLD);
    assert(focus_step(&s,.1,.9,33)==HOLD);
    for(int i=0;i<2;i++) assert(focus_step(&s,2,.48,33)==HOLD);
    assert(focus_step(&s,2,.48,33)==TRACK);
    assert(focus_step(&s,-3,.9,33)==HOLD);
    assert(focus_step(&s,-3,.9,33)==TRACK);
    assert(focus_step(&s,NAN,.99,179)==HOLD);
    assert(focus_step(&s,NAN,.99,1)==REACQUIRE);
    assert(focus_step(&s,4,.2,1000)==HOLD);
    for(unsigned dt=16;dt<=50;dt+=17) {
        s=(Focus){0};
        unsigned elapsed=0;
        do {
            elapsed+=dt;
            assert(elapsed<150);
        } while(focus_step(&s,-2,.42,dt)==HOLD);
        assert(elapsed>=80 && elapsed<80+dt);
    }
    s=(Focus){0};
    assert(focus_step(&s,0,.6,33)==HOLD);
    for(int i=0;i<30;i++) assert(focus_step(&s,i%2?1.6:-1.6,.6,33)==HOLD);
    for(int i=0;i<4;i++) assert(focus_step(&s,-1.6,.6,33)==HOLD);
    assert(focus_step(&s,-1.6,.6,33)==TRACK);
    ManualFocus m={0};
    double patch[]={30,70,30,70};
    double sharp=focus_score(&m,patch,2,2,0);
    double bright[]={60,140,60,140},blur[]={45,55,45,55};
    assert(sharp>0 && sharp==focus_score(&m,bright,2,2,0));
    assert(focus_score(&m,blur,2,2,0)<sharp && m.peak==sharp);
    assert(focus_score(&m,blur,2,2,6)==0);
    assert(focus_score(&m,patch,2,2,20)==0 && m.peak==sharp);
    puts("PASS: jitter, weak motion, reversal, dropout, manual sharpness and peak hold");
}
