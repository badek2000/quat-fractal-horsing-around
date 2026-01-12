ffmpeg -framerate 24 -i frame_%03d.ppm -c:v libx264 -crf 18 -pix_fmt yuv420p julia_high_quality.mp4
