% Input audio signal
clear;
clc;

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

% Plot audio signal in the time domain
figure;
t = (0:length(audioList)-1) / Fs;
plot(t, audioList);
xlabel('Time (seconds)');
ylabel('Amplitude');
title('Recorded Audio Signal');
grid on;

disp(length(audioList))


% Select a 100 ms section of the recording
startTime = 1.0; % Change this to when the tone is playing
windowDuration = 0.1;

startSample = round(startTime * Fs) + 1;
N = round(windowDuration * Fs);

x = audioList(startSample:startSample+N-1);

% Remove DC offset and apply a Hann window
x = x - mean(x);
x = x .* hann(N);

% Calculate FFT
Y = fft(x);
P = abs(Y(1:floor(N/2)+1));
f = (0:floor(N/2)) * Fs/N;

% Plot frequencies
figure;
plot(f, P);
xlim([600 1700]);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('DTMF Frequency Analysis');
grid on;

% Mark expected frequencies for digit 5
hold on;
xline(770, '--r', '770 Hz');
xline(1336, '--r', '1336 Hz');
