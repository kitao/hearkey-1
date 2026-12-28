/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
extern unsigned char ear_table_start[];
extern const unsigned char ear_image[];
/* Raw DEFLATE (RFC 1951). The panel image is expanded once at startup. */
struct PanelTree { unsigned short count[16], symbol[288]; };
struct PanelBits { const unsigned char *next; unsigned bits, available; };
static unsigned panel_bits(struct PanelBits *s,unsigned n){
    while(s->available<n){s->bits|=(unsigned)*s->next++<<s->available;s->available+=8;}
    unsigned v=s->bits&((1U<<n)-1);
    s->bits>>=n;s->available-=n;return v;
}
static void panel_tree(struct PanelTree *t,const unsigned char *lengths,int n){
    unsigned pos=0;
    for(unsigned width=1;width<=15;width++){
        unsigned start=pos;
        for(int i=0;i<n;i++)if(lengths[i]==width)t->symbol[pos++]=i;
        t->count[width]=pos-start;
    }
}
static unsigned panel_symbol(struct PanelBits *s,const struct PanelTree *t){
    unsigned code=0,first=0,offset=0;
    for(unsigned width=1;width<=15;width++){
        code=2*code+panel_bits(s,1);
        if(code-first<t->count[width])return t->symbol[offset+code-first];
        offset+=t->count[width]; first=2*(first+t->count[width]);
    }
    return 0;
}
void unpack_panel_labels(void){
    static unsigned ready;
    if (ready) return;
    ready = 1;
    static struct PanelTree lit,dist;
    static unsigned char lengths[320];
    static const unsigned char order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    struct PanelBits s={ear_image,0,0};
    unsigned char *out=ear_table_start;
    unsigned final;
    do{
        final=panel_bits(&s,1);
        unsigned type=panel_bits(&s,2);
        if(!type){
            s.bits=s.available=0;
            unsigned n=panel_bits(&s,16);panel_bits(&s,16);
            while(n--)*out++=*s.next++;
            continue;
        }
        unsigned nl=288,nd=32;
        if(type==1){
            for(unsigned i=0;i<320;i++)lengths[i]=i<144?8:i<256?9:i<280?7:i<288?8:5;
        }else{
            nl=257+panel_bits(&s,5);nd=1+panel_bits(&s,5);
            unsigned nc=4+panel_bits(&s,4);
            for(unsigned i=0;i<19;i++)lengths[order[i]]=i<nc?panel_bits(&s,3):0;
            panel_tree(&lit,lengths,19);
            for(unsigned i=0;i<nl+nd;){
                unsigned x=panel_symbol(&s,&lit);
                if(x<16)lengths[i++]=x;
                else{
                    unsigned n=x==18?11+panel_bits(&s,7):3+panel_bits(&s,x==16?2:3);
                    unsigned length=x==16?lengths[i-1]:0;
                    while(n--)lengths[i++]=length;
                }
            }
        }
        panel_tree(&lit,lengths,nl);panel_tree(&dist,lengths+nl,nd);
        unsigned x;
        while((x=panel_symbol(&s,&lit))!=256){
            if(x<256){*out++=x;continue;}
            unsigned n=x-254;
            if(x==285)n=258;
            else if(x>=265){
                unsigned extra=(x-261)/4;
                n=3+((4+(x-265)%4)<<extra)+panel_bits(&s,extra);
            }
            unsigned d=panel_symbol(&s,&dist);
            if(d<4)d++;
            else{
                unsigned extra=d/2-1;
                d=1+((2+(d&1))<<extra)+panel_bits(&s,extra);
            }
            while(n--){*out=out[-(int)d];out++;}
        }
    }while(!final);
    __asm__ volatile("csync" ::: "memory");
}
