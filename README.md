# Capstone-Audio-Engineering-Component
Herro, this is a baka-jayla's project for capstoneala. Enjoy

HOW TO RUN:


RUN TEST USING SINEWAVES:
# 1. Compile C code
gcc .\test\sinewaves_test.c .\test\dft.c -I.\test -o sinewavetest -lm

# 2. Run C executable (reads results/loa_release.wav -> exports results/spectrogram_data.csv)
.\sinewavetest.exe

# 3. Plot voice spectrogram results
python .\data\plot_results.py

RUN TEST USING SAMPLE AUDIO:
# 1. Compile C code
gcc .\test\sample_test.c .\test\dft.c -I.\test -o sampletest

# 2. Run C executable (reads results/loa_release.wav -> exports results/spectrogram_data.csv)
.\sampletest.exe

# 3. Plot voice spectrogram results
python .\data\plot_results.py