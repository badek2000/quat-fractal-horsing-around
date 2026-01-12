CC = gcc
CFLAGS = -O3 -fopenmp
FFMPEG = ffmpeg
FRAMES = 480
FPS = 24
TARGET = julia

W ?= 1920
H ?= 1080

.PHONY: all pc phone clean build run encode clean_frames

all: pc

pc:
	$(MAKE) build run encode clean_frames W=1920 H=1200

phone:
	$(MAKE) build run encode clean_frames W=1080 H=1920

build:
	$(CC) $(CFLAGS) -DWIDTH=$(W) -DHEIGHT=$(H) julia.c -o $(TARGET) -lm

run:
	./$(TARGET)

encode:
	$(FFMPEG) -y -framerate $(FPS) -i frame_%03d.ppm -c:v libx264 -crf 18 -pix_fmt yuv420p julia_$(W)x$(H).mp4

clean_frames:
	rm -f frame_*.ppm

clean:
	rm -f $(TARGET) frame_*.ppm *.mp4