#include "photo.h"

Action focus_step(Focus *s,double error,double confidence,unsigned ms) {
    if (!(confidence>=.35 && confidence<=1 && __builtin_isfinite(error))) {
        s->pending=0;
        if (s->lost>=180) return HOLD;
        if (ms>=180-s->lost) {
            *s=(Focus){.lost=180};
            return REACQUIRE;
        }
        s->lost+=ms;
        return HOLD;
    }
    int dir=error>0?1:-1;
    int weak=confidence<.75;
    double threshold=(s->stable?1.4:.75)+(weak?.35:0);
    /* Persistent drift outside tolerance must eventually break lock,
       even inside the extra low-confidence margin. */
    int drift=s->stable && weak && __builtin_fabs(error)>=1.4 && __builtin_fabs(error)<threshold;
    if (!drift && __builtin_fabs(error)<threshold) {
        s->pending=0;
        s->stable=1;
        s->lost=0;
        return HOLD;
    }
    /* Reject sudden reversals and transient background grabs after lock.
       Strong evidence still acquires immediately on a new subject. */
    int reversal=s->direction && s->direction!=dir;
    unsigned required=drift?150:weak?80:(reversal || (s->stable && __builtin_fabs(error)>3)?40:0);
    if (s->pending!=dir || ms>120) {
        s->pending=dir;
        s->samples=0;
        s->evidence_ms=0;
    }
    if (s->samples<3) s->samples++;
    if (s->evidence_ms<150) s->evidence_ms+=ms>50?50:ms;
    if (required && (s->samples<2 || s->evidence_ms<required)) return HOLD;
    s->direction=dir;
    s->lost=s->stable=0;
    return TRACK;
}

/* Subtract expected independent noise power from adjacent differences.
   Normalize by brightness so exposure changes do not dominate the meter. */
double focus_score(ManualFocus *s,const double *p,int w,int h,double noise) {
    if (!s || !p || w<2 || h<2 || w>16384 || h>16384 ||
        !(noise>=0 && __builtin_isfinite(noise))) return 0;
    double energy=0,sum=0;
    for(int y=0;y<h;y++) for(int x=0;x<w;x++) {
        int i=y*w+x;
        double v=p[i];
        if (!__builtin_isfinite(v) || v<0) return 0;
        sum+=v;
        if (x) energy+=(v-p[i-1])*(v-p[i-1]);
        if (y) energy+=(v-p[i-w])*(v-p[i-w]);
    }
    double mean=sum/(w*h);
    if (mean<=3*noise) return 0;
    double power=energy/(2*w*h-w-h)-2*noise*noise;
    if (!(power>0)) return 0;
    double score=__builtin_sqrt(power)/mean;
    if (!__builtin_isfinite(score)) return 0;
    if (score>s->peak) s->peak=score;
    return score;
}
