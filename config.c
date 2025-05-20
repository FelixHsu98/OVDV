#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "config.h"

typedef struct {
	int devCount;
	int windowWidth;
	int windowHeight;
} Args;

static Args args;

/* export var */
int DEVCOUNT;
const int * const *defaultObjCoord = NULL;

/* static var */
static int **objCoord = NULL;

static void usage(char *name)
{
	fprintf(stdout, "Usage: %s [-d]\n", name);
	fprintf(stdout, "\t-d <camera_count>\tSelect how many cameras would like to show on(1-8, default 4)\n");
	fprintf(stdout, "\t-h\tShow the usage of ths application\n");
}

/* Function Name: releaseArgs
 * Description: 
 * 	Free any memory space allocated in config.c
 * Parameters:
 * 	No param
 * 	
 * Return: No return
 */
void releaseArgs()
{
	for (int i = 0; i < args.devCount; i++)
		free(objCoord[i]);

	free(objCoord);
}

static void initDefaultOC()
{
	const int camCount = args.devCount;
	const int ww = args.windowWidth;
	const int wh = args.windowHeight;

	objCoord = malloc(camCount * sizeof(int *));
	if (!objCoord) {
		fprintf(stderr, "**ERROR: failed to alloc object coordinate for device\n**\n");
		exit(1);
	}
	memset(objCoord, 0, camCount * sizeof(int));

	for (int i = 0; i < camCount; i++) {
		objCoord[i] = malloc (4 * sizeof (int));
		if (!objCoord[i]) {
			fprintf(stderr, "**ERROR: failed to alloc object coordinate data**\n");
			exit(1);
		}
		memset(objCoord[i], 0, 4 * sizeof(int));
	}

	if (camCount == 1) {
		objCoord[0][0] = 0;
		objCoord[0][1] = 0;
		objCoord[0][2] = ww;
		objCoord[0][3] = wh;
	} else if (camCount <= 4) {
		int w = ww / 2;
		int h = wh / 2;
		for (int i = 0; i < camCount; i++) {
			objCoord[i][0] = (i % 2) * w;
			objCoord[i][1] = (i / 2) * h;
			objCoord[i][2] = w;
			objCoord[i][3] = h;
		}
	} else if (camCount <= 6) {
		int w = ww / 2;
		int h = wh / 3;
		for (int i = 0; i < camCount; i++) {
			objCoord[i][0] = (i % 2) * w;
			objCoord[i][1] = (2 - i / 2) * h;
			objCoord[i][2] = w;
			objCoord[i][3] = h;
		}
	} else if (camCount <= 8) {
		int w = ww / 2;
		int h = wh / 4;
		for (int i = 0; i < camCount; i++) {
			objCoord[i][0] = (i % 2) * w;
			objCoord[i][1] = (3 - i / 2) * h;
			objCoord[i][2] = w;
			objCoord[i][3] = h;
		}
	}

	defaultObjCoord = (const int * const *)objCoord;
}

static void initDefaultArgs()
{
	char media_cmd1[256];
	char media_cmd2[256];

	if (args.devCount == 0)
		args.devCount = 4;
	if (args.windowWidth == 0)
		args.windowWidth = 1920;
	if (args.windowHeight == 0)
		args.windowHeight = 1080;

	initDefaultOC();
	DEVCOUNT = args.devCount;

	system("media-ctl -d /dev/media0 -r");
	for (int i = 0; i < DEVCOUNT; i++ ) {	
		if (i < 4) {
			sprintf(media_cmd1, "media-ctl -d /dev/media0 -l \"'rcar_csi2 fe500000.csi2':%d -> 'VIN%d output':0 [1]\"", i + 1, i);
			sprintf(media_cmd2, "media-ctl -d /dev/media0 -V \"'rcar_csi2 fe500000.csi2':%d [fmt:Y10_1X10/1920x1020 field:none\"]", i + 1);
		} else {
			sprintf(media_cmd1, "media-ctl -d /dev/media0 -l \"'rcar_csi2 fe540000.csi2':%d -> 'VIN%d output':0 [1]\"", i - 3, i + 4);
			sprintf(media_cmd2, "media-ctl -d /dev/media0 -V \"'rcar_csi2 fe540000.csi2':%d [fmt:Y10_1X10/1920x1020 field:none\"]", i - 3);
		}
		system(media_cmd1);
		system(media_cmd2);
	}
}

/* Function Name: parseArgs
 * Description: 
 * 	To load the image named filename in runtime and return the Ptr.
 * 	Users call this function need to free the Ptr by calling
 * 	esFree or handle by themself if it won't be needd anymore
 * Parameters:
 * 	argc: Input. Number of argument parsed into this app
 * 	argc: Input. Arguments parsed into this app
 * 	
 * Return: No return
 */
void parseArgs(int argc, char *argv[])
{
	int opt;

	memset(&args, 0, sizeof(args));
	while ((opt = getopt(argc, argv, "d:h")) != -1) {
		switch(opt) {
		case 'd':
			args.devCount = atoi(optarg);
			if (args.devCount < 1 || args.devCount > 8) {
				args.devCount = 0;
				fprintf(stderr, "Invalid camera count(1-8): %s, using default value\n", optarg);
			}
			break;
		case 'h':
		default:
			usage(argv[0]);
			exit(1);
		};
	}

	initDefaultArgs();
}
