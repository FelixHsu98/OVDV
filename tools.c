#define STB_EASY_FONT_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "stb_easy_font.h"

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
 * 	Users call this function need to free the Ptr by calling
 * 	esFree or handle by themself if it won't be needd anymore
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
 * 	Users call this function need to free the Ptr by calling
 * 	esFree or handle by themself if it won't be needd anymore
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
 * 	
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

static void quadToTriangle(const int quadsCount, char *quadBuffer, char *triangleBuffer)
{
	float *triangles = (float *)triangleBuffer;
	int tri_index = 0;
	for (int i = 0; i < quadsCount; i++) {
		float* quad = (float *)&quadBuffer[i * 4 * 4 * sizeof(float)];
		// Triangle 1
		triangles[tri_index++] = quad[0]; triangles[tri_index++] = quad[1];
		triangles[tri_index++] = quad[4]; triangles[tri_index++] = quad[5];
		triangles[tri_index++] = quad[8]; triangles[tri_index++] = quad[9];
		// Triangle 2
		triangles[tri_index++] = quad[0]; triangles[tri_index++] = quad[1];
		triangles[tri_index++] = quad[8]; triangles[tri_index++] = quad[9];
		triangles[tri_index++] = quad[12]; triangles[tri_index++] = quad[13];
	}
}

/* Function Name: calculateFps
 * Description: 
 * 	To calculate how many frames each second rendered and print
 * 	to the console log
 * Parameters:
 * 	No param
 * 	
 * Return: return 1 if FPS is ready to draw, else return 0
 */
int calculateFps(int *quadsCount, char *fpsBuffer)
{
	static __thread int frame_count = 0;
	static __thread int start_flag = 0;
	static __thread struct timespec start;
	static __thread char quadBuffer[5000];
	struct timespec current;
	double elapsed;
	char fps_text[64];

	if (start_flag == 0) {
		clock_gettime(CLOCK_MONOTONIC, &start);
		start_flag = 1;
	}

	frame_count++;
	clock_gettime(CLOCK_MONOTONIC, &current);

	elapsed = (current.tv_sec - start.tv_sec) +
		  (current.tv_nsec - start.tv_nsec) / 1e9;

	if (elapsed >= 1.0) {
		double fps = (double)frame_count / elapsed;
		sprintf(fps_text, "FPS: %.3f", fps);
		*quadsCount = stb_easy_font_print(10, 15, fps_text, NULL, quadBuffer, sizeof(quadBuffer));
		quadToTriangle(*quadsCount, quadBuffer, fpsBuffer);
		//printf("FPS: %.2f\t Rendered %d frames in %.3f msec\n", fps, frame_count, elapsed * 1e3);
		frame_count = 0;
		start = current;
		return 1;
	}
	return 0;
}

/* Function Name: ortho
 * Description: 
 * 	To create the tranformation matrix for FPS vertices
 * 	Imaging your screen is [0 1920] from left to right and
 * 	[0 1080] from top to bottom. This matrix transforms the
 * 	vertex coordiante from object coordinate to NDC [-1 1].
 * 	If you would like to scale up the font size, just simply
 * 	divide the position of "right" and "bottom" by the ratio
 * Parameters:
 * 	matrix: Output. float[16] to store the data
 * 	left: Input. Position of the left plane
 * 	right: Input. Position of the right plane
 * 	bottom: Input. Position of the bottom plane
 * 	top: Input. Position of the top plane
 * 	
 * Return: No return
 */
void ortho(float *matrix, float left, float right, float bottom, float top)
{
	float near = -1.0f, far = 1.0f;

	matrix[0] = 2.0f / (right - left);
	matrix[1] = 0.0f;
	matrix[2] = 0.0f;
	matrix[3] = 0.0f;

	matrix[4] = 0.0f;
	matrix[5] = 2.0f / (top - bottom);
	matrix[6] = 0.0f;
	matrix[7] = 0.0f;

	matrix[8] = 0.0f;
	matrix[9] = 0.0f;
	matrix[10] = -2.0f / (far - near);
	matrix[11] = 0.0f;
	
	matrix[12] = -(right + left) / (right - left);
	matrix[13] = -(top + bottom) / (top - bottom);
	matrix[14] = -(far + near) / (far - near);
	matrix[15] = 1.0f;
}
