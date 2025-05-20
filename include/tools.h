#ifndef __TOOLS_H__
#define __TOOLS_H__

#include <signal.h>
#include <errno.h>

static inline void set_sigaction(int signal, const struct sigaction *action)
{
        struct sigaction old_action;

        sigaction(signal, NULL, &old_action); 
        if (old_action.sa_handler != SIG_IGN) {
                int ret = sigaction(signal, action, NULL);
                if (ret == -1) {
                        printf("sigaction failed when setting signal to %i; errno = %i: %s\n",
                                signal, errno, strerror(errno));
                }
        }
}

char *LoadImage(const char *filename);
char *LoadShaderSrc(const char *filename);
void generateUYVY10bitColorBars(uint16_t *buffer, int width, int height);
int calculateFps(int *quadsCount, char *fpsBuffer);
void ortho(float *matrix, float left, float right, float bottom, float top);

#endif
