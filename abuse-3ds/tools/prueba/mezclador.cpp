#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
#include "sdlport/sound.h"
#include "platform.h"
int sfx_volume=127,music_volume=127; static void(*mx)(int16_t*,int);
char const*plat_data_dir(){return getenv("ABUSE_DATA");} char const*plat_save_dir(){return "/tmp/claude-0/s/871432339940/scratchpad/snd/";}
bool plat_audio_start(void(*m)(int16_t*,int)){mx=m;return true;} void plat_audio_stop(){} void plat_audio_lock(){} void plat_audio_unlock(){}
int main(int c,char**v){ sound_init(0,0); int bad=0;
 const char*nm[]={"intro","acero","tuneles","colmena","turbina","sotano","alarma","oxido","reactor","vacio","caza","victoria"};
 int lv[]={-1,0,2,3,4,5,6,7,8,10,11,-2};
 for(int k=0;k<12;k++){ char fn[64]; if(lv[k]<0)strcpy(fn,lv[k]==-1?"music/intro.hmi":"music/victory.hmi"); else sprintf(fn,"music/abuse%02d.hmi",lv[k]);
  FILE*f=fopen((std::string(v[1])+"/"+nm[k]+".wav").c_str(),"rb"); fseek(f,0,2); long n=(ftell(f)-44)/4; fseek(f,44,0); std::vector<int16_t> w(n*2); fread(w.data(),4,n,f); fclose(f);
  song s(fn); s.play(127); int16_t b[640]; std::vector<int16_t> o; while((long)o.size()<n*4+44100*4){mx(b,320); o.insert(o.end(),b,b+640);}
  // busca el inicio (fundido del tema anterior) y mide relacion senal/ruido
  int off=0; double best=-1; for(int d=0;d<9000;d++){double e=0; for(int i=20000;i<21000;i++)e+=o[2*(i+d)]*(double)w[2*i]; if(e>best){best=e;off=d;}}
  off = k ? 2240 : 0; auto snr=[&](long a,long z){double S=0,N=0;for(long i=a;i<z&&2*(i+off)+1<(long)o.size();i++)for(int h=0;h<2;h++){double r=w[2*(i%n)+h]*9/16.*4064/4096*1,e=o[2*(i+off)+h]-r;S+=r*r;N+=e*e;}return 10*log10(S/N);};
  double a=snr(10000,n),z=snr(n,n+2000),q=snr(n,2*n); printf("%-9s inicio %d  SNR vuelta 1 %.1f dB, empalme %.1f dB, vuelta 2 %.1f dB\n",nm[k],off,a,z,q); if(a<18||q<18)bad++;
 }
 // avalancha de efectos
 { song s("music/abuse11.hmi"); s.play(127); sound_effect*e[4]={new sound_effect("sfx/zap2.wav"),new sound_effect("sfx/grenad01.wav"),new sound_effect("sfx/poof06.wav"),new sound_effect("sfx/adie02.wav")};
  int pk=0,clip=0; int16_t b[640]; for(int i=0;i<3000;i++){ for(int j=0;j<3;j++) e[rand()%4]->play(rand()%128,128,rand()%256); if(i%500==499){int j=rand()%4;delete e[j];const char*q[]={"sfx/zap2.wav","sfx/grenad01.wav","sfx/poof06.wav","sfx/adie02.wav"};e[j]=new sound_effect(q[j]);} mx(b,320); for(int k=0;k<640;k++){pk=abs(b[k])>pk?abs(b[k]):pk;clip+=abs(b[k])>=32767;}}
  printf("avalancha: pico %d, recortes %d\n",pk,clip); sound_effect r("sfx/noexiste.wav"); r.play(); for(auto x:e)delete x; }
 { sound_effect z("sfx/ball01.wav"); song s("music/abuse11.hmi"); s.play(0); int16_t b[640]; for(int i=0;i<200;i++)mx(b,320); z.play(127,128,255); double L=0,Rr=0; for(int i=0;i<10;i++){mx(b,320);for(int k=0;k<320;k++){L+=abs(b[2*k]);Rr+=abs(b[2*k+1]);}} printf("panpot 255 -> izq/der = %.2f\n",L/Rr); }
 sfx_volume=60; music_volume=30; sound_save_volume(); sfx_volume=music_volume=127; sound_init(0,0); printf("volumen guardado: %d %d\n",sfx_volume,music_volume); sound_uninit(); return bad; }
