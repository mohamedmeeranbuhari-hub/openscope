// ========================================================================
// BLOCK 1: Global Declarations & Configuration (MEMORY OPTIMIZED)
// ========================================================================

#define EIDSP_QUANTIZE_FILTERBANK 0
#include <IITB_inferencing.h> 

#define PIEZO_PIN 34               
#define BASELINE 1400.0            
#define SCALING_FACTOR 16.0        
#define NUM_READINGS 3             
#define MURMUR_THRESHOLD 0.60      

// REVERTED: Back to a standard static array
float features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];


// ========================================================================
// BLOCK 2: System Initialization
// ========================================================================

void setup() {
    Serial.begin(115200);
    delay(2000); 

    Serial.println("\n=================================================");
    Serial.println("The Short Circuits - Heartbeat AI Starting...");
    Serial.println("=================================================");

    analogReadResolution(12);

    ei_printf("Inferencing settings:\n");
    ei_printf("\tSampling Frequency: %d Hz\n", EI_CLASSIFIER_FREQUENCY);
    ei_printf("\tFrame size: %d samples\n", EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE);
    Serial.println("=================================================");
}
// ========================================================================
// BLOCK 3: The Master Probability Engine (Main Loop)
// ========================================================================

void loop() {
    bool murmur_detected_flag = false;

    Serial.println("\n=================================================");
    Serial.println("--- New Patient Analysis ---");
    Serial.println("Place sensor firmly on chest.");
    Serial.println("Holding for 6 seconds of continuous data acquisition...");
    Serial.println("=================================================");
    
    delay(2000); 

    for (int reading_count = 1; reading_count <= NUM_READINGS; reading_count++) {
        
        Serial.print("-> Analyzing Window ");
        Serial.print(reading_count);
        Serial.println("...");

        Acquire_And_Scale_Audio();

        signal_t signal;
        Create_AI_Signal(&signal);

        ei_impulse_result_t result = { 0 };
        Execute_Inference(&signal, &result);

        float murmur_confidence = 0.0;
        
        for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
            if (strcmp(result.classification[ix].label, "murmur") == 0) {
                murmur_confidence = result.classification[ix].value;
            }
        }

        Serial.print("   [Result] Murmur Confidence: ");
        Serial.println(murmur_confidence, 4); 

        if (murmur_confidence >= MURMUR_THRESHOLD) {
            murmur_detected_flag = true;
            Serial.println("   [WARNING] Turbulent acoustic signature detected in this window.");
        }
    }

    Handle_Final_Diagnosis(murmur_detected_flag);

    Serial.println("Session complete. Waiting 5 seconds before next patient...");
    delay(5000); 
}


// ========================================================================
// BLOCK 4: Data Acquisition & Signal Math
// ========================================================================

void Acquire_And_Scale_Audio() {
    uint32_t sample_interval_us = 1000000 / EI_CLASSIFIER_FREQUENCY;

    for (int i = 0; i < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; i++) {
        uint32_t start_time = micros();
        
        int raw_adc_value = analogRead(PIEZO_PIN);
        
        features_buffer[i] = (raw_adc_value - BASELINE) * SCALING_FACTOR;
        
        while ((micros() - start_time) < sample_interval_us) {
            // Busy wait
        }
    }
}


// ========================================================================
// BLOCK 5: Edge Impulse Signal Wrapping & Execution
// ========================================================================

void Create_AI_Signal(signal_t *signal) {
    int err = numpy::signal_from_buffer(features_buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, signal);
    if (err != 0) {
        Serial.print("   [CRITICAL FAULT] Failed to create signal. Error: ");
        Serial.println(err);
    }
}

void Execute_Inference(signal_t *signal, ei_impulse_result_t *result) {
    EI_IMPULSE_ERROR r = run_classifier(signal, result, false);
    if (r != EI_IMPULSE_OK) {
        Serial.print("   [CRITICAL FAULT] Neural Network crashed. Error: ");
        Serial.println(r);
    } else {
        Serial.print("   [Performance] DSP: ");
        Serial.print(result->timing.dsp);
        Serial.print(" ms | NN Inference: ");
        Serial.print(result->timing.classification);
        Serial.println(" ms");
    }
}


// ========================================================================
// BLOCK 6: Result Handling & Actuation
// ========================================================================

void Handle_Final_Diagnosis(bool murmur_flag) {
    Serial.println("\n=================================================");
    Serial.println("              DIAGNOSTIC REPORT                  ");
    Serial.println("=================================================");

    if (murmur_flag) {
        Serial.println("FINAL VERDICT : ABNORMAL - MURMUR DETECTED");
        Serial.println("ACTION        : Advise clinical echocardiogram.");
    } else {
        Serial.println("FINAL VERDICT : NORMAL HEARTBEAT");
        Serial.println("ACTION        : No acoustic anomalies detected.");
    }
    
    Serial.println("=================================================\n");
}