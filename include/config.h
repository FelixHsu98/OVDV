#ifndef __CONFIG_H__
#define __CONFIG_H__

typedef struct {
	int camera_id;
	int queue_id;
	int display_id;
} Routing;

extern int DEVCOUNT;
extern int DISPLAY_MODE;
extern int WINDOW_WIDTH;
extern int WINDOW_HEIGHT;
extern const int * const *defaultObjCoord __attribute__((unused));
extern Routing routing[8];

#define BUFCOUNT 4

#define CONFIG_CAM_ID	0
#define	CONFIG_DIS_ID	1
#define	CONFIG_QUE_ID	2

static const char *default_cam_path[8] __attribute__((unused)) = {"/dev/video0", "/dev/video1", "/dev/video2", "/dev/video3",
								  "/dev/video4", "/dev/video5", "/dev/video6", "/dev/video7"};

int parseArgs(int argc, char *argv[]);
void releaseArgs();
int lookup_id(int type);

#endif
