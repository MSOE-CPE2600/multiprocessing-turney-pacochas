# Overview

The project expands on the mandel.c file by creating a new file called mandelmovie.c, which generates 50 images that progressively zooms in and creates a small movie to show the intricate details of a Mandelbrot.

The goal of the program is to measure the runtime performace as the number of child processes varies. The program uses fork() to create a configurable number of child processes, dividing the work evenly amongst the children. The timing is calculated by using gettimeofday() to collect total runtime.
Update - Threads are implemented along with the child processes to make the runtime quicker with each thread processing a frame in sections depending on how many threads are used.

## Runtime Table

    num child	num thread	proc time
    1	        1	        93.426
    2	        2	        39.029
    3	        3	        31.934
    4	        4	        23.849
    5	        5	        20.921
    6    	    6	        20.381
    7	        7	        19.909
    8	        8	        18.852
    9	        9	        18.879
    10	        10	        18.816

## Results

As the number of child processes increases, total runtime decreases due to parallel execution—up to a point. The speedup is significant from 1 to 5 processes and threads. However, beyond 5 processes and threads, the improvement diminishes because:

    - The number of frames (50) becomes too small to efficiently utilize many workers.

    - Process creation and context-switching overhead increases.

    - All processes contend for CPU resources, especially on machines with limited cores.

Thus, the results demonstrate typical parallel performance behavior: strong speedup initially, followed by diminishing returns.

## Movie Generation

After creating the 50 frames (mandel0.jpg through mandel49.jpg), the final movie was generated using the following command:

    ffmpeg -framerate 30 -i mandel%d.jpg -pix_fmt yuv420p mandel.mp4

This produced a smooth zoom animation into the Mandelbrot set.
