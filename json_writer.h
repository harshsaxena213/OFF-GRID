#pragma once

#include "types.h"

void trimComma(String& o);
void jf(String& o, const char* fmt, ...);
void jEsc(String& o, const char* str);
void oOpen(String& o, const char* key);
void aOpen(String& o, const char* key);
void jEnd(String& o, char c);
void fS(String& o, const char* k, const char* v);
void fU(String& o, const char* k, uint32_t v);
void fI(String& o, const char* k, int32_t v);
void fB(String& o, const char* k, bool v);
void fN(String& o, const char* k);
void fF(String& o, const char* k, double v, int prec);
void sItem(String& o, const char* v);
