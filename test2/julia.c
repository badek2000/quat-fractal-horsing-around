#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

#ifndef WIDTH
#define WIDTH 1920
#endif

#ifndef HEIGHT
#define HEIGHT 1200
#endif

#define MAX_ITER 120
#define FRAMES 3780
#define SAMPLES 4

typedef struct { double a, b, c, d; } Quat;
typedef struct { unsigned char r, g, b; } Color;

static const Color BG_COLOR      = {0x1B, 0x1B, 0x1B}; 
static const Color TEAL_ACCENT   = {0x00, 0x80, 0x67}; 
static const Color ORANGE_ACCENT = {0xFF, 0x90, 0x00}; 
static const Color WHITE         = {0xFF, 0xFF, 0xFF};

static inline Quat quat_sq(Quat q) {
    return (Quat){q.a*q.a - q.b*q.b - q.c*q.c - q.d*q.d, 2.0*q.a*q.b, 2.0*q.a*q.c, 2.0*q.a*q.d};
}

static inline Quat quat_add(Quat q1, Quat q2) {
    return (Quat){q1.a+q2.a, q1.b+q2.b, q1.c+q2.c, q1.d+q2.d};
}

static inline double quat_mag_sq(Quat q) {
    return q.a*q.a + q.b*q.b + q.c*q.c + q.d*q.d;
}

Color lerp(Color c1, Color c2, double t) {
    return (Color){
        (unsigned char)(c1.r + t * (c2.r - c1.r)),
        (unsigned char)(c1.g + t * (c2.g - c1.g)),
        (unsigned char)(c1.b + t * (c2.b - c1.b))
    };
}

void render_frame(int frame_num) {
    char filename[64];
    sprintf(filename, "frame_%03d.ppm", frame_num);
    FILE *fp = fopen(filename, "wb");
    if (!fp) return;

    fprintf(fp, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    unsigned char *row = malloc(WIDTH * 3);

    double progress = (double)frame_num / FRAMES;
    double angle = progress * M_PI / 2;

    Quat C = {
        -0.745 + 0.08 * cos(angle), 
        0.113 + 0.08 * sin(angle),
        0.04 * cos(angle * 2.0),
        0.04 * sin(angle * 2.0)
    };

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            double r_sum = 0, g_sum = 0, b_sum = 0;

            for (int sy = 0; sy < SAMPLES; sy++) {
                for (int sx = 0; sx < SAMPLES; sx++) {
                    double aspect = (double)WIDTH / HEIGHT;
                    Quat z;
                    if (aspect > 1.0) {
                        z.a = 2.2 * (2.0 * (x + (double)sx/SAMPLES) / WIDTH - 1.0) * aspect;
                        z.b = 2.2 * (2.0 * (y + (double)sy/SAMPLES) / HEIGHT - 1.0);
                    } else {
                        z.a = 2.2 * (2.0 * (x + (double)sx/SAMPLES) / WIDTH - 1.0);
                        z.b = 2.2 * (2.0 * (y + (double)sy/SAMPLES) / HEIGHT - 1.0) / aspect;
                    }
                    z.c = 0.0; z.d = 0.0;

                    int iter = 0;
                    while (quat_mag_sq(z) < 4.0 && iter < MAX_ITER) {
                        z = quat_add(quat_sq(z), C);
                        ++iter;
                    }

                    Color final;
                    if (iter == MAX_ITER) {
                        final = BG_COLOR;
                    } else {
                        double dist = sqrt(quat_mag_sq(z));
                        double smoothed = iter - log2(log2(dist));

                        // Color blending
                        double t = 0.5 + 0.5 * sin(smoothed * 0.12 + progress * 2.0 * M_PI);
                        t = pow(t, 1.3); 
                        Color base = lerp(TEAL_ACCENT, ORANGE_ACCENT, t);

                        // Edge highlight
                        double edge = pow(sin(smoothed * 0.08), 12);
                        final = lerp(base, WHITE, edge * 0.3);

                        // Ambient Depth
                        double depth = 0.4 + 0.6 * (1.0 - exp(-smoothed * 0.06));
                        final.r *= depth; final.g *= depth; final.b *= depth;

                        // Vignette
                        double dx = (double)x/WIDTH - 0.5, dy = (double)y/HEIGHT - 0.5;
                        double v = 1.0 - (dx*dx + dy*dy) * 0.9;
                        final.r *= v; final.g *= v; final.b *= v;
                    }
                    r_sum += final.r; g_sum += final.g; b_sum += final.b;
                }
            }
            row[x*3+0] = (unsigned char)(r_sum / (SAMPLES*SAMPLES));
            row[x*3+1] = (unsigned char)(g_sum / (SAMPLES*SAMPLES));
            row[x*3+2] = (unsigned char)(b_sum / (SAMPLES*SAMPLES));
        }
        fwrite(row, 1, WIDTH * 3, fp);
    }
    fclose(fp);
    free(row);
}

int main() {
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < FRAMES; i++) {
        render_frame(i);
        if (i % 20 == 0) printf("Rendered %d/%d\n", i, FRAMES);
    }
    return 0;
}
