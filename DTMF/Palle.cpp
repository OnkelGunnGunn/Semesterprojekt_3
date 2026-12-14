// Stepper Motor Control with Coil Sequence
#include <Arduino.h>

// Pin configuration (4 coils)
int coil1 = 8;
int coil2 = 9;
int coil3 = 10;
int coil4 = 11;

// Time to run motor (milliseconds)
int runtime = 5000;

// Delay between steps (milliseconds)
int stepDelay = 5;

// 8-step sequence table (1 = coil ON, 0 = coil OFF)
// Each row is: [coil1, coil2, coil3, coil4]
int sequenceForward[8][4] = {
    {1, 0, 0, 0},  // Step 1
    {1, 1, 0, 0},  // Step 2
    {0, 1, 0, 0},  // Step 3
    {0, 1, 1, 0},  // Step 4
    {0, 0, 1, 0},  // Step 5
    {0, 0, 1, 1},  // Step 6
    {0, 0, 0, 1},  // Step 7
    {1, 0, 0, 1}   // Step 8
};

// Reverse sequence (goes backward)
int sequenceReverse[8][4] = {
    {1, 0, 0, 1},  // Step 8
    {0, 0, 0, 1},  // Step 7
    {0, 0, 1, 1},  // Step 6
    {0, 0, 1, 0},  // Step 5
    {0, 1, 1, 0},  // Step 4
    {0, 1, 0, 0},  // Step 3
    {1, 1, 0, 0},  // Step 2
    {1, 0, 0, 0}   // Step 1
};

void setup() {
    // Set all coil pins as output
    pinMode(coil1, OUTPUT);
    pinMode(coil2, OUTPUT);
    pinMode(coil3, OUTPUT);
    pinMode(coil4, OUTPUT);
}

void loop() {
    // Run motor forward for specified time
    rotateMotor(runtime, sequenceForward);
    
    delay(1000);
    
    // Run motor reverse for specified time
    rotateMotor(runtime, sequenceReverse);
    
    delay(1000);
}

void rotateMotor(int timeMs, int sequence[8][4]) {
    long startTime = millis();
    int step = 0;
    
    while (millis() - startTime < timeMs) {
        // Send current step to coils
        digitalWrite(coil1, sequence[step][0]);
        digitalWrite(coil2, sequence[step][1]);
        digitalWrite(coil3, sequence[step][2]);
        digitalWrite(coil4, sequence[step][3]);
        
        delay(stepDelay);
        
        // Move to next step
        step = step + 1;
        
        // Wrap around
        if (step > 7) step = 0;
    }
    
    // Turn off all coils
    digitalWrite(coil1, LOW);
    digitalWrite(coil2, LOW);
    digitalWrite(coil3, LOW);
    digitalWrite(coil4, LOW);
}