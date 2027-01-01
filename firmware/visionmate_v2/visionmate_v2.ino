#include "BluetoothA2DPSource.h"
#include <math.h>

BluetoothA2DPSource a2dp_source;
const char *device_name = "M90 pro";

// ----- Ultrasonic Sensor Pins (Safe ESP32 GPIOs) -----
const int trigPins[4] = {2, 16, 14, 26}; // L2, L1, R1, R2
const int echoPins[4] = {4, 17, 25, 27};

// ----- Audio & Timing Settings -----
const int sample_rate = 44100;
const int amplitude = 10000;
const float pi2 = 2.0 * M_PI; // Standard M_PI used

int current_volume = 80;

// Dynamic Frequency & Audio variables
volatile float freq_left = 0.0;
volatile float freq_right = 0.0;
float angle_left = 0.0;
float angle_right = 0.0;

// Audio Sample-based Beep Generator (Bug Fix for Glitchy Audio)
volatile uint32_t beep_period_samples = 13230; // Default ~300ms (44100 * 0.3)
uint32_t sample_counter = 0;
bool should_beep = true;

// Reconnection flag
volatile bool reconnect_needed = false; 

// Distance variables
int leftDist = 200;
int rightDist = 200;
int frontDist = 200;

// Distance reader function (Optimized Timeout)
int getDistance(int trigPin, int echoPin) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    // 10ms timeout prevents audio buffer underrun
    long duration = pulseIn(echoPin, HIGH, 10000); 
    int distance = duration * 0.034 / 2;
    if (distance <= 0 || distance > 200) distance = 200; 
    return distance;
}

//---------------------------------------------------
// Audio callback (Sample-Accurate Stereo Engine)
//---------------------------------------------------
int32_t get_sound_data(Frame *data, int32_t len)
{
    float deltaAngleLeft = pi2 * freq_left / sample_rate;
    float deltaAngleRight = pi2 * freq_right / sample_rate;

    for (int i = 0; i < len; i++)
    {
        // Sample-accurate timing logic (Eliminates millis() race condition)
        sample_counter++;
        if (sample_counter >= beep_period_samples) {
            should_beep = !should_beep;
            sample_counter = 0;
        }

        int16_t sample_left = 0;
        int16_t sample_right = 0;

        if (should_beep)
        {
            if (freq_left > 0)  sample_left = amplitude * sin(angle_left);
            if (freq_right > 0) sample_right = amplitude * sin(angle_right);
        }

        angle_left += deltaAngleLeft;
        if (angle_left >= pi2) angle_left -= pi2;

        angle_right += deltaAngleRight;
        if (angle_right >= pi2) angle_right -= pi2;

        data[i].channel1 = sample_left;  
        data[i].channel2 = sample_right; 
    }

    return len;
}

// ----- Connection Monitoring -----
void connection_state_changed(esp_a2d_connection_state_t state, void *ptr)
{
    Serial.print("Connection State: ");
    Serial.println(a2dp_source.to_str(state));

    if(state == ESP_A2D_CONNECTION_STATE_DISCONNECTED)
    {
        Serial.println("Lost Earbuds!");
        reconnect_needed = true; 
    }
}

//---------------------------------------------------
// Setup
//---------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(2000);
    Serial.println("Initializing VisionMate V2 (Optimized)...");

    for (int i = 0; i < 4; i++) {
        pinMode(trigPins[i], OUTPUT);
        pinMode(echoPins[i], INPUT);
    }

    a2dp_source.set_auto_reconnect(false);

    esp_bt_pin_type_t pin_type = ESP_BT_PIN_TYPE_FIXED;
    esp_bt_pin_code_t pin_code = {0};
    esp_bt_gap_set_pin(pin_type, 0, pin_code);

    a2dp_source.set_on_connection_state_changed(connection_state_changed);
    a2dp_source.set_volume(current_volume);

    a2dp_source.start(device_name, get_sound_data);
    Serial.println("Scanning for M90 pro...");
}

//---------------------------------------------------
// Loop
//---------------------------------------------------
void loop()
{
    if(reconnect_needed)
    {
        reconnect_needed = false;
        Serial.println("Reconnecting...");
        a2dp_source.start(device_name, get_sound_data);
    }

    int distance[4];
    for (int i = 0; i < 4; i++) {
        distance[i] = getDistance(trigPins[i], echoPins[i]);
        delay(10); // Crosstalk interference এড়াতে সামান্য ডিলে
    }

    leftDist = distance[0];
    rightDist = distance[3];
    frontDist = min(distance[1], distance[2]);

    bool leftObstacle = (leftDist <= 80);
    bool rightObstacle = (rightDist <= 80);
    bool frontObstacle = (frontDist <= 80);

    int target_delay_ms = 300;

    // ----- নির্দিষ্ট ফ্রিকোয়েন্সি ও ডাইনামিক বিপিং স্পিড লজিক -----
    if (frontObstacle) 
    {
        // সামনে বাধা থাকলে দুই কানেই ফিক্সড ১২০০ হার্টজ বাজবে
        freq_left = 1200.0;
        freq_right = 1200.0; 
        
        // দূরত্ব যত কমবে, বিপিং তত দ্রুত হবে (৬0ms থেকে ২৫০ms)
        int clampedDist = constrain(frontDist, 10, 80);
        target_delay_ms = map(clampedDist, 10, 80, 60, 250); 
    } 
    else if (leftObstacle && rightObstacle) 
    {
        // দুই পাশে একসাথে বাধা থাকলে দুই কানেই ফিক্সড ৮০০ হার্টজ বাজবে
        freq_left = 800.0;
        freq_right = 800.0;
        
        int clampedLeft = constrain(leftDist, 10, 80);
        int clampedRight = constrain(rightDist, 10, 80);
        target_delay_ms = map((clampedLeft + clampedRight)/2, 10, 80, 80, 300);
    }
    else if (leftObstacle) 
    {
        // শুধু বামে বাধা থাকলে বাম কানে ৫০০ হার্টজ বাজবে, ডান কান শান্ত থাকবে
        freq_left = 500.0;
        freq_right = 0.0; 
        
        int clampedLeft = constrain(leftDist, 10, 80);
        target_delay_ms = map(clampedLeft, 10, 80, 100, 400);
    } 
    else if (rightObstacle) 
    {
        // শুধু ডানে বাধা থাকলে ডান কানে ৫০০ হার্টজ বাজবে, বাম কান শান্ত থাকবে
        freq_left = 0.0; 
        freq_right = 500.0;
        
        int clampedRight = constrain(rightDist, 10, 80);
        target_delay_ms = map(clampedRight, 10, 80, 100, 400);
    } 
    else 
    {
        // কোনো বাধা না থাকলে আওয়াজ বন্ধ
        freq_left = 0.0;
        freq_right = 0.0;
        target_delay_ms = 300;
    }

    // মিলি-সেকেন্ডকে অডিও স্যাম্পল কাউন্টে কনভার্ট করা (44100Hz এর জন্য)
    beep_period_samples = (sample_rate * target_delay_ms) / 1000;

    // Serial debugging
    Serial.print("L2: "); Serial.print(distance[0]);
    Serial.print(" L1: "); Serial.print(distance[1]);
    Serial.print(" R1: "); Serial.print(distance[2]);
    Serial.print(" R2: "); Serial.print(distance[3]);
    Serial.print(" | Delay MS: "); Serial.println(target_delay_ms);

    delay(30); 
}
