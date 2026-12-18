
% DTMF detection using the Goertzel algorithm
clear;
clc;
close all;

% Settings
Fs = 8000;       % Sampling frequency (Hz)
duration = 3;    % Recording duration (seconds)

% Record audio
recorder = audiorecorder(Fs, 16, 1);
disp('Recording...');
recordblocking(recorder, duration);
disp('Recording finished.');

% Store audio samples
audioList = getaudiodata(recorder, 'double');

% Plot audio signal
figure;
t = (0:length(audioList)-1) / Fs;
plot(t, audioList);
xlabel('Time (seconds)');
ylabel('Amplitude');
title('Recorded Audio Signal');
grid on;

% Select a section of the recording
startTime = 1.0;       % Change to when the tone is playing
windowDuration = 0.1;  % 100 ms

startSample = round(startTime * Fs) + 1;
N = round(windowDuration * Fs);

if startSample + N - 1 > length(audioList)
    error('Selected audio section exceeds recording length.');
end

x = audioList(startSample:startSample+N-1);

% Remove DC offset and apply Hann window
x = x - mean(x);
x = x .* hann(N);

% Standard DTMF frequencies
lowFreqs  = [697, 770, 852, 941];
highFreqs = [1209, 1336, 1477, 1633];
frequencies = [lowFreqs, highFreqs];

% DTMF keypad mapping
keypad = ['1', '2', '3', 'A';
          '4', '5', '6', 'B';
          '7', '8', '9', 'C';
          '*', '0', '#', 'D'];

% Goertzel algorithm
% Evaluate the exact target frequencies
magnitudes = zeros(size(frequencies));

for i = 1:length(frequencies)
    omega = 2 * pi * frequencies(i) / Fs;
    coeff = 2 * cos(omega);

    s1 = 0;
    s2 = 0;

    for n = 1:N
        s0 = x(n) + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    end

    power = s1^2 + s2^2 - coeff * s1 * s2;
    magnitudes(i) = sqrt(max(power, 0));
end

% Separate low and high frequency magnitudes
lowMagnitudes = magnitudes(1:4);
highMagnitudes = magnitudes(5:8);

% Find strongest frequency in each group
[lowPeak, lowIndex] = max(lowMagnitudes);
[highPeak, highIndex] = max(highMagnitudes);

% Display all frequency magnitudes
fprintf('\nGoertzel frequency analysis:\n');

for i = 1:length(frequencies)
    fprintf('%4d Hz: %.6f\n', frequencies(i), magnitudes(i));
end

% Basic detection: require both groups to contain a signal
threshold = 0.01;  % Adjust based on microphone and recording level

if lowPeak > threshold && highPeak > threshold
    detectedKey = keypad(lowIndex, highIndex);

    fprintf('\nDetected low frequency:  %d Hz\n', ...
        lowFreqs(lowIndex));
    fprintf('Detected high frequency: %d Hz\n', ...
        highFreqs(highIndex));
    fprintf('Detected DTMF key: %c\n', detectedKey);
else
    fprintf('\nNo DTMF tone detected (threshold not met).\n');
end

% Plot all frequency magnitudes
figure;
bar(frequencies, magnitudes);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('Goertzel Analysis of All DTMF Frequencies');
grid on;
xticks(frequencies);
xtickangle(45);

