#ifndef __TOOLS_H__
#define __TOOLS_H__

char *LoadImage(const char *filename);
char *LoadShaderSrc(const char *filename);
void generateUYVY10bitColorBars(uint16_t *buffer, int width, int height);

#endif
