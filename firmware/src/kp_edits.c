/* SPDX-License-Identifier: GPL-3.0-only */
/* A/B sector extension in the unused 288 bytes AFTER the existing tail.
 * Retains Clipper's user record, side and tail layouts. */
typedef struct { uint32_t magic; uint8_t size[16],data[264];uint32_t crc; } kp_edits_t;
typedef struct { up_tail_t legacy; kp_edits_t edits; } kp_tail_t;
typedef struct {hy_patch_t patch;hy_wheel_t wheel;} kp_sound_t;
_Static_assert(sizeof(up_bank_t)+sizeof(kp_tail_t)<=3840 && sizeof(kp_sound_t)<256,"preset capacity");
static kp_edits_t kp_bank[UP_BANKS],kp_next;
static kp_tail_t kp_io;
static int kp_writing;
static uint32_t kp_begin(const kp_edits_t *b,uint32_t i)
{
    uint32_t n=0;for(uint32_t j=0;j<i;j++)n+=2u*b->size[j];return n;
}
static int kp_base(kp_sound_t *a,int slot,int rate)
{
    memset(a,0,sizeof *a);
    if((uint32_t)slot<HY_NFACTORY){a->patch=HY_FACTORY[slot];return 1;}
    return klib_decode(slot,rate,&a->patch,&a->wheel);
}
static int kp_pack(uint32_t k,int capture)
{
    const kp_edits_t *b=&kp_bank[k/16];
    uint32_t n=0;
    memset(&kp_next,0,sizeof kp_next);kp_next.magic=0x3145504b;
    for(uint32_t j=0;j<16;j++){
        if(j!=k%16){
            uint32_t off=kp_begin(b,j),len=b->size[j]*2;
            if(n+len>264 || off+len>264)return 0;
            memcpy(kp_next.data+n,b->data+off,len);n+=len;kp_next.size[j]=b->size[j];
        }else if(capture && TSEL->eng_req==ENGI_HYBRID){
            kp_sound_t ref,now={*perf_patch(),osc_state()};
            if(!kp_base(&ref,TSEL->p[P_E3],TSEL->p[P_E4]))return 0;
            const uint8_t *x=(const uint8_t*)&ref,*y=(const uint8_t*)&now;
            for(uint32_t i=0;i<sizeof ref;i++)if(x[i]!=y[i]){
                if(n+2>264)return 0;
                kp_next.data[n++]=(uint8_t)i;kp_next.data[n++]=y[i];kp_next.size[j]++;
            }
        }
    }
    kp_next.crc=st_crc32(&kp_next,sizeof kp_next-4);return 1;
}
static int kp_stage(track_t *t,uint32_t k,int slot,int rate)
{
    uint32_t tr=(uint32_t)(t-trk);
    kp_sound_t a;
    if(tr>=NPART || !kp_base(&a,slot,rate))return 0;
    const kp_edits_t *b=&kp_bank[k/16];
    uint32_t start=kp_begin(b,k%16),end=start+b->size[k%16]*2;
    if(end>264)return 0;
    for(uint32_t j=start;j<end;j+=2){
        if(b->data[j]>=sizeof a)return 0;
        ((uint8_t*)&a)[b->data[j]]=b->data[j+1];
    }
    for(int i=0;i<3;i++)if(a.wheel.octave[i]<-1 || a.wheel.octave[i]>2)return 0;
    if(a.wheel.attack>127 || a.wheel.decay>127)return 0;
    for(int i=0;i<20;i++)if(a.wheel.fxk[i]>127)return 0;
    if(a.wheel.fxk[0]>1 || a.wheel.fxk[2]>19 || a.wheel.fxk[5]>2 || a.wheel.fxk[6]>3)return 0;
    hy_set_patch_for_slot(tr,&a.patch,slot,a.wheel);
    klib_seen[tr]=slot;klib_rate[tr]=rate;return 1;
}
