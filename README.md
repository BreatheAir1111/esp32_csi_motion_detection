# esp32_csi_motion_detection

Detects motion using WiFi signals, using ESP32 to receive signal from router. The ESP32 pings the router 10 times a second, read the csi from every packet it receives, applied a low-pass filter to reduce noise, and compares each packet with the last packetr to detect motion. Version 1 compares the average signal strength, and version 2 compares each of the 128 frequencies in one packet, i ignore the packet that dont have 256 csi values. also calibrated the detection threshold by repeatedly collecting still and motion data. The main limitation is signal noise: even after filtering, so false detections happens sometime.

demo video and serial monitor output are in the docs folder
