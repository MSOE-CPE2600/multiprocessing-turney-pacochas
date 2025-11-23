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

// mandelmovie.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <pthread.h>
#include <math.h>
#include "jpegrw.h"

#define MAX_THREADS 20

typedef struct {
    imgRawImage *img;
    double xmin, xmax, ymin, ymax;
    int max;
    int start_row, end_row;
} thread_arg_t;

static int iterations_at_point(double cx, double cy, int max) {
    double zx = 0.0, zy = 0.0;
    double zx2 = 0.0, zy2 = 0.0;

    int iter = 0;
    while (iter < max && (zx2 + zy2) <= 4.0) {
        zy = 2.0 * zx * zy + cy;
        zx = zx2 - zy2 + cx;
        zx2 = zx * zx;
        zy2 = zy * zy;
        iter++;
    }
    return iter;
}

int iteration_to_color( int iters, int max )
{
	int color = 0xFFFFFF*iters/(double)max;
	return color;
}


static void *compute_region(void *arg) {
    thread_arg_t *A = (thread_arg_t *)arg;
    imgRawImage *img = A->img;

    int width = img->width;
    int height = img->height;

    double dx = (A->xmax - A->xmin) / (double)(width - 1);
    double dy = (A->ymax - A->ymin) / (double)(height - 1);

    for (int j = A->start_row; j < A->end_row; j++) {
        double y = A->ymin + j * dy;
        for (int i = 0; i < width; i++) {
            double x = A->xmin + i * dx;
            int it = iterations_at_point(x, y, A->max);
            setPixelCOLOR(img, i, j, iteration_to_color(it, A->max));
        }
    }
    return NULL;
}

static void compute_image(imgRawImage *img,
                          double xmin, double xmax,
                          double ymin, double ymax,
                          int max)
{
    int width = img->width;
    int height = img->height;

    double dx = (xmax - xmin) / (double)(width - 1);
    double dy = (ymax - ymin) / (double)(height - 1);

    for (int j = 0; j < height; j++) {
        double y = ymin + j * dy;
        for (int i = 0; i < width; i++) {
            double x = xmin + i * dx;
            int it = iterations_at_point(x, y, max);
            setPixelCOLOR(img, i, j, iteration_to_color(it, max));
        }
    }
}

void generate_frame(int frame, double xcenter, double ycenter,
                    double scale, int width, int height, int max, int num_threads)
{
    char filename[64];
    sprintf(filename, "mandel%d.jpg", frame);

    imgRawImage *img = initRawImage(width, height);
    setImageCOLOR(img, 0);

    double xmin = xcenter - scale / 2.0;
    double xmax = xcenter + scale / 2.0;
    double yscale = scale * ((double)height / (double)width);
    double ymin = ycenter - yscale / 2.0;
    double ymax = ycenter + yscale / 2.0;

    if (num_threads <= 1) {
        compute_image(img, xmin, xmax, ymin, ymax, max);
    } else {
        if (num_threads > MAX_THREADS) num_threads = MAX_THREADS;

        pthread_t threads[MAX_THREADS];
        thread_arg_t args[MAX_THREADS];
        int created = 0;

        int rows_per = height / num_threads;
        int remainder = height % num_threads;
        int row = 0;

        for (int t = 0; t < num_threads; t++) {
            int start = row;
            int chunk = rows_per + (t < remainder ? 1 : 0);
            int end = start + chunk;

            args[t].img = img;
            args[t].xmin = xmin;
            args[t].xmax = xmax;
            args[t].ymin = ymin;
            args[t].ymax = ymax;
            args[t].max = max;
            args[t].start_row = start;
            args[t].end_row = end;

            row = end;

            if (pthread_create(&threads[t], NULL, compute_region, &args[t]) != 0) {
                perror("pthread_create");
                break;
            }
            created++;
        }

        for (int t = 0; t < created; t++)
            pthread_join(threads[t], NULL);
    }

    storeJpegImageFile(img, filename);
    freeRawImage(img);
}

int main(int argc, char *argv[])
{
    int num_children = 1;
    int num_threads = 1;
    double xcenter = 0;
    double ycenter = 0;
    double scale_start = 4.0;
    int width = 1000, height = 1000, max = 1000;

    char c;
    while ((c = getopt(argc, argv, "p:t:x:y:s:W:H:m:")) != -1) {
        switch (c) {
            case 'p': num_children = atoi(optarg); break;
            case 't': num_threads = atoi(optarg); break;
            case 'x': xcenter = atof(optarg); break;
            case 'y': ycenter = atof(optarg); break;
            case 's': scale_start = atof(optarg); break;
            case 'W': width = atoi(optarg); break;
            case 'H': height = atoi(optarg); break;
            case 'm': max = atoi(optarg); break;
            default: break;
        }
    }

    if (num_threads < 1) num_threads = 1;
    if (num_threads > MAX_THREADS) num_threads = MAX_THREADS;

    printf("Running with %d child processes and %d threads per child...\n",
           num_children, num_threads);

    struct timeval t0, t1;
    gettimeofday(&t0, NULL);

    int total_frames = 50;
    double scale_factor = 0.98;

    int frames_per_child = (total_frames + num_children - 1) / num_children;

    for (int cpid = 0; cpid < num_children; cpid++) {
        pid_t pid = fork();

        if (pid == 0) {
            int start = cpid * frames_per_child;
            int end = start + frames_per_child;
            if (end > total_frames) end = total_frames;

            for (int f = start; f < end; f++) {
                double scale = scale_start;
                for (int i = 0; i < f; i++)
                    scale *= scale_factor;

                printf("Child %d creating frame %d\n", getpid(), f);
                generate_frame(f, xcenter, ycenter, scale, width, height, max, num_threads);
            }
            exit(0);
        }
    }

    for (int i = 0; i < num_children; i++)
        wait(NULL);

    gettimeofday(&t1, NULL);

    double elapsed = (t1.tv_sec - t0.tv_sec) +
                     (t1.tv_usec - t0.tv_usec) / 1e6;

    printf("\nTotal runtime with %d processes and %d threads: %.6f seconds\n",
           num_children, num_threads, elapsed);

    return 0;
}
