#ifndef __CONFIG_H__
#define __CONFIG_H__

extern int DEVCOUNT;
extern const int * const *defaultObjCoord __attribute__((unused));

#define BUFCOUNT 4

static const char *default_cam_path[8] __attribute__((unused)) = {"/dev/video0", "/dev/video1", "/dev/video2", "/dev/video3",
								  "/dev/video4", "/dev/video5", "/dev/video6", "/dev/video7"};

void parseArgs(int argc, char *argv[]);
void releaseArgs();

#endif
