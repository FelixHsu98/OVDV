#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static char *__LoadFile(const char *filename)
{
	FILE *file = fopen(filename, "rb");
	if (!file) {
		printf("**ERROR: failed to open the shader source %s, please check the file again.**\n", filename);
		return NULL;
	}

	fseek(file, 0, SEEK_END);
	long sz = ftell(file);
	fseek(file, 0, SEEK_SET);

	char *src = (char *)malloc(sz + 1);
	if (!src) {
		printf("**ERROR: failed to allocate mem for shader %s.\n**", filename);
		fclose(file);
		return NULL;
	}

	fread(src, 1, sz, file);
	src[sz] = '\0';
	fclose(file);

	return src;
}

/* Function Name: LoadShaderSrc
 * Description: 
 * 	To load the image named filename in runtime and return the Ptr.
 * 	Users call this function need to handle and free the Ptr by themself
 * 	if it won't be needd anymore
 * Parameters:
 * 	filename: Input. Specify the image's path and name
 * 	
 * Return: Ptr to the image src
 */
char *LoadImage(const char *filename)
{
	char *src = __LoadFile(filename);
	return src;
}

/* Function Name: LoadShaderSrc
 * Description: 
 * 	To load the shader named filename in runtime and return the Ptr.
 * 	Users call this function need to handle and free the Ptr by themself
 * 	if it won't be needd anymore
 * Parameters:
 * 	filename: Input. Specify the shader's path and name
 * 	
 * Return: Ptr to the shader src
 */
char *LoadShaderSrc(const char *filename)
{
	char *src = __LoadFile(filename);
	return src;
}

/* Function Name: generateUYVY10bitColorBard
 * Description: 
 * 	To write 8 color bars(white, yellow, cyan, green, magenta, red, blue, black)
 * 	to the memory space(buffer) with size(width) x (height). Each data in the color
 * 	bars is formated into 10bits UYVY
 * Parameters:
 * 	buffers: Input. Memory space to store the color bars
 * 	width: Input. Width of the image you wish, like ->(1920) x (1080)
 * 	height: Input. Height of the image you wish, like (1920) x (1080) <-
 * Return: No return
 */
void generateUYVY10bitColorBars(uint16_t *buffer, int width, int height)
{
    const int barCount = 8;
    const int barWidth = width / barCount;

    // YUV values (8-bit) for each bar
    const uint8_t Y[8] = {235, 210, 170, 145, 107, 81, 41, 16};
    const uint8_t U[8] = {128, 16, 166, 54, 202, 90, 240, 128};
    const uint8_t V[8] = {128, 146, 16, 34, 222, 240, 110, 128};

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += 2) {
            int barIndex = x / barWidth;
            if (barIndex >= barCount) barIndex = barCount - 1;

            uint16_t y0 = Y[barIndex] << 2;  // Convert to 10-bit
            uint16_t y1 = Y[barIndex] << 2;
            uint16_t u  = U[barIndex] << 2;
            uint16_t v  = V[barIndex] << 2;

            int pixelIndex = (y * width + x) / 2 * 4;
            buffer[pixelIndex + 0] = u;
            buffer[pixelIndex + 1] = y0;
            buffer[pixelIndex + 2] = v;
            buffer[pixelIndex + 3] = y1;
        }
    }
}
