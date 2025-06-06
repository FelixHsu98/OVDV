#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "config.h"

typedef struct {
	int devCount;
	int displayMode;
	int windowWidth;
	int windowHeight;
} Args;

static Args args;
static int max_camera_id;
static int max_queue_id;
static int max_display_id;

/* export var */
int DEVCOUNT;
int DISPLAY_MODE;
int WINDOW_WIDTH = 1920;
int WINDOW_HEIGHT = 1080;
const int * const *defaultObjCoord = NULL;
Routing routing[8];

/* static var */
static int **objCoord = NULL;

static void usage(char *name)
{
	fprintf(stdout, "Usage: %s [-d]\n", name);
	fprintf(stdout, "\t-d <camera_count>\tSelect how many cameras would like to show on(1-8, default 4)\n");
	fprintf(stdout, "\t-D <display_mode>\tSelect the mode showing on(1. Connector 1; 2. Connector 2; 3. Split, default 3)\n");
	fprintf(stdout, "\t\t\t\tSplit mode only effect on camera count > 4, camera count less than 4 will downgrade to mode 1\n");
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

int lookup_id(int type)
{
	static int cur_camera_id = 0;
	static int cur_queue_id = 0;
	static int cur_display_id = 0;
	int ret;

	switch (type) {
	case CONFIG_CAM_ID:
		if (cur_camera_id < max_camera_id)
			ret = cur_camera_id++;
		else
			ret = -1;
		break;
	case CONFIG_DIS_ID:
		if (cur_display_id < max_display_id)
			ret = cur_display_id++;
		else
			ret = -1;
		break;
	case CONFIG_QUE_ID:
		if (cur_queue_id < max_queue_id)
			ret = cur_queue_id++;
		else
			ret = -1;
		break;
	default:
		fprintf(stderr, "Warning: Unknown id type\n");
		ret = -1;
	};

	return ret;
}

static void initDefaultOC()
{
	const int camCount = args.devCount;
	const int disMode = args.displayMode;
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

	if (disMode == 3) {
		if (camCount <= 8) {
			int w = ww / 2;
			int h = wh / 2;
			for (int i = 0; i < 4; i++) {
				objCoord[i][0] = (i % 2) * w;
				objCoord[i][1] = (1 - i / 2) * h;
				objCoord[i][2] = w;
				objCoord[i][3] = h;
			}
			for (int i = 4; i < camCount; i++) {
				objCoord[i][0] = objCoord[i - 4][0];
				objCoord[i][1] = objCoord[i - 4][1];
				objCoord[i][2] = objCoord[i - 4][2];
				objCoord[i][3] = objCoord[i - 4][3];
			}
		}
	} else {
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
				objCoord[i][1] = (1 - i / 2) * h;
				objCoord[i][2] = w;
				objCoord[i][3] = h;
			}
		} else if (camCount <= 6) {
			int w = ww / 3;
			int h = wh / 2;
			for (int i = 0; i < camCount; i++) {
				objCoord[i][0] = (i % 3) * w;
				objCoord[i][1] = (1 - i / 3) * h;
				objCoord[i][2] = w;
				objCoord[i][3] = h;
			}
		} else if (camCount <= 8) {
			int w = ww / 4;
			int h = wh / 2;
			for (int i = 0; i < camCount; i++) {
				objCoord[i][0] = (i % 4) * w;
				objCoord[i][1] = (1 - i / 4) * h;
				objCoord[i][2] = w;
				objCoord[i][3] = h;
			}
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
	if ((args.displayMode == 0 || args.displayMode == 3) && args.devCount < 4)
		args.displayMode = 1;
	if (args.windowWidth == 0)
		args.windowWidth = 1920;
	if (args.windowHeight == 0)
		args.windowHeight = 1080;

	initDefaultOC();
	DEVCOUNT = args.devCount;
	DISPLAY_MODE = args.displayMode;

	max_camera_id = args.devCount;
	max_display_id = (args.displayMode == 3)? 2: 1;
	max_queue_id = (args.displayMode == 3)? 2: 1;

	if (args.displayMode == 3) {
		for (int i = 0; i < 8; i++) {
			routing[i].camera_id = i; 
			routing[i].queue_id = i / 4; 
			routing[i].display_id = i / 4; 
		}
	} else {
		for (int i = 0; i < 8; i++) {
			routing[i].camera_id = i; 
			routing[i].queue_id = 0; 
			routing[i].display_id = 0; 
		}
	}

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
 * Return: Return 0 if success, else return -1
 */
int parseArgs(int argc, char *argv[])
{
	int opt;

	memset(&args, 0, sizeof(args));
	while ((opt = getopt(argc, argv, "d:D:h")) != -1) {
		switch(opt) {
		case 'd':
			args.devCount = atoi(optarg);
			if (args.devCount < 1 || args.devCount > 8) {
				args.devCount = 0;
				fprintf(stderr, "Invalid camera count(1-8): %s, using default value\n", optarg);
			}
			break;
		case 'D':
			args.displayMode = atoi(optarg);
			if (args.displayMode < 1 || args.displayMode > 3) {
				args.displayMode = 0;
				fprintf(stderr, "Invalid display mode(1-3): %s using default value\n", optarg);
			}
			break;
		case 'h':
		default:
			usage(argv[0]);
			return -1;;
		};
	}

	initDefaultArgs();

	return 0;
}
