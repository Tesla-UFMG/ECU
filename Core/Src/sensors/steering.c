/*
 * steering.c
 *
 *  Created on: May 11, 2020
 *      Author: renanmoreira
 */

#include "sensors/steering.h"
#include "main.h"
#include "CAN/general_can_data_manager.h"

extern volatile uint16_t ADC_DMA_buffer[ADC_LINES];

uint16_t steering_adc_raw;
uint16_t previous_adc_raw = 0;
int32_t delta = 0;
int32_t steering_position_adc = 0;
float steering_angle;
float steering_rad=0;
float steering_wheel_rad=0;
uint16_t first_value = 0;
uint16_t internal_wheel;
bool is_initialized = false;

uint16_t yaw_rate_teste = 0;

uint16_t buf[WINDOW];     // circular buffer of last WINDOW raw samples
uint8_t  idx = 0;
uint32_t sum = 0;
bool     primed = false;
void steering_read(void* argument) {

	UNUSED(argument);

    for (;;) {
        ECU_ENABLE_BREAKPOINT_DEBUG();
        //Read the ADC value from the steering sensor.

        // wait_for_rtd();

        steering_adc_raw = moving_average(ADC_DMA_buffer[STEERING_WHEEL_E]);

        yaw_rate_teste = ((int16_t)(general_get_value(GYRO_Z)));

        log_data(ID_REGEN_BRAKE_STATE, 9U);
        log_data(ID_DEBUG_1, yaw_rate_teste);
        log_data(ID_DEBUG_2, 20U);
        log_data(ID_DEBUG_3, 100U);
        //Store the initial ADC steering sensor.
        if(!is_initialized){
        	first_value = steering_adc_raw;
        }

        //Difference between the current and previous ADC readings.
        //Handle ADC wraparound.
        delta = (int32_t)steering_adc_raw - (int32_t)previous_adc_raw;

        //Detect ADC wraparound using the difference (delta) between consecutive samples.
        //A large positive or negative delta indicates that the ADC reading crossed zero.
        //Starts after the first sample, when a previous reading is available.
        if(is_initialized){
        	if(delta > ADC_MAX_VALUE/2){
        		delta -= ADC_MAX_VALUE;
        	}
        	else if(delta < -ADC_MAX_VALUE/2){
        		delta += ADC_MAX_VALUE;
        	}
        	//Accumulate all ADC deltas using the first reading as the zero reference.
        	steering_position_adc += delta;
        }

        //Convert the accumulated ADC counts to an angle in radians.
        // steering_rad = (steering_position_adc * ((2.0f * PI)/ADC_MAX_VALUE));

        steering_rad = dados_planta.steering_angle;
        steering_wheel_rad = steering_rad/STEERING_RATIO;
        
        // steering_angle = steering_rad*180.0/PI;
        set_global_var_value(STEERING_WHEEL, (STEERING_WHEEL_t)(steering_wheel_rad));
        //STEERING_WHEEL_t steering_wheel = get_global_var_value(STEERING_WHEEL);
        uint16_t  steering_wheel = (uint16_t)((steering_wheel_rad+(2*PI))*1000);
        //steering_angle = steering_wheel/1000 - 2*PI;
        log_data(ID_STEERING_WHEEL, steering_wheel);


        if (steering_position_adc > SENSOR_DEAD_ZONE) {
            set_global_var_value(INTERNAL_WHEEL, (INTERNAL_WHEEL_t)DIREITA);
        } else if (steering_position_adc < -SENSOR_DEAD_ZONE ) {
              set_global_var_value(INTERNAL_WHEEL, (INTERNAL_WHEEL_t)ESQUERDA);
        } else {
              set_global_var_value(INTERNAL_WHEEL, (INTERNAL_WHEEL_t)CENTRO);
        }

        internal_wheel =  (uint16_t)(get_global_var_value(INTERNAL_WHEEL));
        log_data(ID_INTERNAL_WHEEL, internal_wheel);
        previous_adc_raw = steering_adc_raw;

        is_initialized = true;

    	osDelay(STEERING_DELAY);

        //return(volante);
    }
}

uint16_t moving_average(uint16_t new_sample) {
		sum -= buf[idx];               // drop the oldest contribution
		buf[idx] = new_sample;         // overwrite oldest slot
		sum += new_sample;             // add the newest
		idx = (idx + 1) % WINDOW;
		if (!primed && idx == 0) primed = true;
		return primed ? (sum / WINDOW) : (sum / (idx ? idx : 1));
}
