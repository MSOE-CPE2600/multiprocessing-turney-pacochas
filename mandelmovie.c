/*
* Filename: mandelmovie.c
* Author: Sebastian Pacocha
* Date: 11/12/2025
* Description: Creates 50 images by progressively changing one or more image parameters.
*  The program can run with up to 20 threads. The file will be saved as a .mp4 file.
* Compilation: gcc -o mandelmovie mandelmovie.c jpegrw.c -ljpeg
* Run: ./mandelmovie
* Run movie: ffmpeg -framerate 30 -i mandel%d.jpg -pix_fmt yuv420p mandel.mp4
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include "jpegrw.h"
#define MAX_THREADS 20
static int iteration_to_color(int iters, int max);
static int iterations_at_point(double x, double y, int max);
static void compute_image(imgRawImage *img,
                          double xmin, double xmax,
                          double ymin, double ymax,
                          int max);

void generate_frame(int frame, double xcenter, double ycenter,
                    double scale, int width, int height, int max);
int main(int argc, char *argv[])
{
    int num_children = 1;
    double xcenter = 0;
    double ycenter = 0;
    double scale_start = 4.0;
    int width = 1000, height = 1000, max = 1000;

    char c;
    while ((c = getopt(argc, argv, "p:x:y:s:W:H:m:")) != -1) {
        switch (c) {
            case 'p': num_children = atoi(optarg); 
                break;
            case 'x': xcenter = atof(optarg); 
                break;
            case 'y': ycenter = atof(optarg); 
                break;
            case 's': scale_start = atof(optarg); 
                break;
            case 'W': width = atoi(optarg); 
                break;
            case 'H': height = atoi(optarg); 
                break;
            case 'm': max = atoi(optarg); 
                break;
        }
    }

    printf("Running with %d child processes...\n", num_children);

    // timing
    struct timeval t0, t1;
    gettimeofday(&t0, NULL);

    int total_frames = 50;
    double scale_factor = 0.98;  // zoom in each frame

    int frames_per_child = (total_frames + num_children - 1) / num_children;

    for (int cpid = 0; cpid < num_children; cpid++) {
        pid_t pid = fork();

        if (pid == 0) {
            // Child
            int start = cpid * frames_per_child;
            int end = start + frames_per_child;
            if (end > total_frames) end = total_frames;

            for (int f = start; f < end; f++) {
                double scale = scale_start;
                for (int i = 0; i < f; i++)
                    scale *= scale_factor;

                printf("Child %d creating frame %d\n", getpid(), f);
                generate_frame(f, xcenter, ycenter, scale, width, height, max);
            }
            exit(0);
        }
    }

    // Parent waits
    for (int i = 0; i < num_children; i++) {
        wait(NULL);
    }

    // End timing
    gettimeofday(&t1, NULL);

    double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1e6;

    printf("\nTotal runtime with %d processes: %.6f seconds\n",
           num_children, elapsed);

    return 0;
}

void generate_frame(int frame, double xcenter, double ycenter,
                    double scale, int width, int height, int max)
{
    char filename[64];
    sprintf(filename, "mandel%d.jpg", frame);

    imgRawImage *img = initRawImage(width, height);
    setImageCOLOR(img, 0);

    double xmin = xcenter - scale / 2;
    double xmax = xcenter + scale / 2;
    double yscale = scale * ((double)height / (double)width);
    double ymin = ycenter - yscale / 2;
    double ymax = ycenter + yscale / 2;

    compute_image(img, xmin, xmax, ymin, ymax, max);

    storeJpegImageFile(img, filename);
    freeRawImage(img);
}
static void compute_image(imgRawImage *img,
                          double xmin, double xmax,
                          double ymin, double ymax,
                          int max)
{
    int width = img->width;
    int height = img->height;

    for (int j = 0; j < height; j++) {
        for (int i = 0; i < width; i++) {
            double x = xmin + i * (xmax - xmin) / width;
            double y = ymin + j * (ymax - ymin) / height;
            int iters = iterations_at_point(x, y, max);
            setPixelCOLOR(img, i, j, iteration_to_color(iters, max));
        }
    }
}
static int iterations_at_point(double x, double y, int max) {
    double x0 = x, y0 = y;
    int iter = 0;

    while ((x*x + y*y <= 4) && iter < max) {
        double xt = x*x - y*y + x0;
        double yt = 2*x*y + y0;
        x = xt;
        y = yt;
        iter++;
    }
    return iter;
}
// --- Mandelbrot logic copied from previous program ---
static int iteration_to_color(int iters, int max) {
    return 0xFFFFFF * iters / (double)max;
}