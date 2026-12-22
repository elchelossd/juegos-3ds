#pragma once
#include <stdbool.h>
void save_load(const char *path, int *best, unsigned *endings); // ceros si no existe o esta danado
bool save_store(const char *path, int best, unsigned endings);
