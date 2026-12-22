// Dibuja varias escenas como SVG dentro de un HTML para revisarlas en PC.
#include "../source/draw.h"
#include "../source/gfx.h"
#include <stdarg.h>
#include <stdio.h>
static void col(unsigned c){printf("rgba(%u,%u,%u,%.2f)",c&255,c>>8&255,c>>16&255,(c>>24)/255.0);}
void g_rect(float x,float y,float w,float h,unsigned c){printf("<rect x='%f' y='%f' width='%f' height='%f' fill='",x,y,w,h);col(c);puts("'/>");}
void g_ellipse(float x,float y,float a,float b,unsigned c){printf("<ellipse cx='%f' cy='%f' rx='%f' ry='%f' fill='",x,y,a,b);col(c);puts("'/>");}
void g_tri(float a,float b,float c,float d,float e,float f,unsigned k){printf("<path d='M%f %fL%f %fL%f %fz' fill='",a,b,c,d,e,f);col(k);puts("'/>");}
void g_line(float a,float b,float c,float d,float w,unsigned k){printf("<path d='M%f %fL%f %f' stroke-width='%f' stroke='",a,b,c,d,w);col(k);puts("'/>");}
void g_text(float x,float y,float s,int al,float m,unsigned c,const char*f,...){va_list v;va_start(v,f);printf("<text x='%f' y='%f' font-size='%f' text-anchor='%s' fill='",x,y+22*s,22*s,al?"middle":"start");col(c);printf("'>");vprintf(f,v);puts("</text>");va_end(v);}
void g_sprite(int id,float x,float y,float s,float a){const ArtPart*p=&artPart[id];printf("<image href='/home/user/ultima-ronda/art/%s.png' x='%f' y='%f' width='%f' height='%f' opacity='%f'/>\n",p->name,x,y,p->w*s,p->h*s,a);}
void g_tinted(int id,float x,float y,float s,unsigned c){(void)id;g_ellipse(x+10*s,y+10*s,9.5f*s,9.5f*s,c);}
static void shot(Game*g,float t){static int n;Ui u={t,n%3==1?.3f:0,n%2,true,true,true};n++;printf("<div><svg width='400' height='240'>");draw_top(g,&u,0);printf("</svg><br><svg width='320' height='240'>");draw_bottom(g,&u);puts("</svg></div>");}
static void run(Game*g,int st){for(int i=0;i<9999&&g->state!=st;i++)game_update(g,.02f);}
static void set(Game*g,int st){g->state=st;g->t=1;}
int main(void){Game g;game_init(&g,1234);puts("<meta charset=utf8><style>body{margin:0;display:flex;flex-wrap:wrap;gap:8px;width:1632px;font-family:sans-serif;background:#888}div{text-align:center}</style>");
g.endings=5;g.best=9;shot(&g,1);game_confirm(&g);game_confirm(&g);game_confirm(&g);shot(&g,1);game_skip(&g);g.match=5;g.herLimit=32;g.veil=1;shot(&g,2);
run(&g,99);game_confirm(&g);run(&g,ST_PICK);g.cards[3]=2;g.cards[4]=1;g.candles=2;g.me=9;run(&g,99);game_card(&g,CARD_TRADE);shot(&g,2);game_glass(&g,2);for(int i=0;i<30;i++)game_update(&g,.02f);shot(&g,3);for(int i=0;i<60;i++)game_update(&g,.02f);shot(&g,3);
set(&g,ST_SAVED);shot(&g,3);set(&g,ST_SHOP);g.coins=6;shot(&g,3);g.match=8;set(&g,ST_LOSE);shot(&g,3);g.story=3;g.page=1;set(&g,ST_STORY);shot(&g,3);set(&g,ST_CHOICE);shot(&g,3);set(&g,ST_ENDING);g.ending=END_LAST;shot(&g,3);}
