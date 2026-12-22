// Capa minima de dibujo: citro2d en la 3DS, SVG en PC.
#pragma once
#include "art_parts.h"
#define RGB(r,g,b) RGBA(r,g,b,255)
#define RGBA(r,g,b,a) ((unsigned)(r)|((unsigned)(g)<<8)|((unsigned)(b)<<16)|((unsigned)(a)<<24))
enum { AL_LEFT, AL_CENTER };
void g_rect(float x, float y, float w, float h, unsigned c);
void g_ellipse(float cx, float cy, float rx, float ry, unsigned c);
void g_tri(float x0, float y0, float x1, float y1, float x2, float y2, unsigned c);
void g_line(float x0, float y0, float x1, float y1, float w, unsigned c);
void g_sprite(int id, float x, float y, float s, float alpha);     // x,y: esquina superior izquierda
void g_tinted(int id, float x, float y, float s, unsigned c);         // la silueta, de un solo color
void g_text(float x, float y, float scale, int align, float maxw, unsigned c, const char *fmt, ...);
