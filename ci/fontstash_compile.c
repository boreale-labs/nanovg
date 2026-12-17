// Compiles fontstash with the single stb_truetype.h, in memory mode and, with
// -DSTREAM, in streaming mode (FONTSTASH_STREAM_IMPLEMENTATION).
#define FONTSTASH_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef STREAM
#define FONTSTASH_STREAM_IMPLEMENTATION
#endif
#include "fontstash.h"
int main(void){return 0;}
