#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define PPM_HEADER "P6"
#define MAX_COLOR 255
#define HEIGHT    1000
#define WIDTH     2000

typedef struct { 
    long x;
    long y;
} point_t;

double calc_dist(long x1, long y1, long x2, long y2) {
    long dx = x2 - x1;
    long dy = y2 - y1;
    return sqrt((double)(dx * dx) + (double)(dy * dy));
}

int create_color_gradient(FILE* fd, size_t height, size_t width, point_t p1, point_t p2) {
    if (!fd) return -1;
    fprintf(fd, "%s\n%zu %zu\n%d\n", PPM_HEADER, width, height, MAX_COLOR);

    unsigned char* row_buffer = malloc(width * 3);
    if (!row_buffer) return -1;

    for (size_t y = 0; y < height; ++y) {
        for (size_t x = 0; x < width; ++x) {
            double d1 = calc_dist(x, y, p1.x, p1.y);
            double d2 = calc_dist(x, y, p2.x, p2.y);
            
            double wave1 = sin(d1 * 0.05);
            double wave2 = sin(d2 * 0.05);

            double angle = atan2((double)y - (double)height/2, (double)x - (double)width/2);
            
            int r = (int)(127.5 * (1.0 + sin(wave1 + angle)));
            int g = (int)(127.5 * (1.0 + cos(wave2 - angle)));
            int b = (int)(d1 * 0.01 + d2 * 0.01);

            row_buffer[x * 3 + 0] = (unsigned char)r;
            row_buffer[x * 3 + 1] = (unsigned char)g;
            row_buffer[x * 3 + 2] = (unsigned char)b;
        }
        fwrite(row_buffer, 1, width * 3, fd);
    }

    free(row_buffer);
    return 0;
}

int main(void) {
    point_t p1 = {WIDTH / 3, HEIGHT / 2};
    point_t p2 = {WIDTH / 2, HEIGHT / 3};
    
    FILE* fd = fopen("siema_trippy.ppm", "wb");
    if (!fd) return -1;

    create_color_gradient(fd, HEIGHT, WIDTH, p1, p2);
    
    fclose(fd);
    return 0;
}
