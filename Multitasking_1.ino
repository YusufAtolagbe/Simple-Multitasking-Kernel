//A SIMPLE MULTITASKING KERNEL


//////INCLUDES

#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// needed for timer interrupts and our little multitasking kernel
#include "TimerOne.h"

// needed to read the DHT11 temp+humidity sensor
#include "DHT_Async.h"


////DEFINES

#define   D   8
#define   E   2
#define   C   3
#define   F   7
#define   G   6
#define   B   4
#define   A   5  


/////////////CONSTANTS AND MACROS

// for LED blink task
const uint8_t LED_pin    = 12; // use this pin to blink LED, use 220-330 ohm resistor in series to GND

// for analog POTENTIOMETER read task
const uint8_t analog_pin = A2; // use this pin to read analog value (connect to wiper of POT 1-100K)

const uint8_t buzzer_pin = 11;/////////buzzer pin

// for photocell sensor
const uint8_t photocell_pin = A3; // 5V------10K----(pin A1)---photo cell -- GND
                                  // additionally, try placing 0.1-1uF from (pin A1) node to GND to "integrate" signal and smooth it

// for analog joystick
const int analogJoystick_Pin_X  = A1;   // these simply connect to the Vx, Vy of joystick respectively
const int analogJoystick_Pin_Y  = A0;   // don't forget Vcc, and GND to joystick

// task modes supported are run all and run single per interrupt
const uint8_t TASK_MODE_RUN_ALL    = 0;
const uint8_t TASK_MODE_RUN_SINGLE = 1;

volatile int16_t gAnalogValue;
char stringBuffer[128]; 

// this controls the task mode, can be changed in real time
int8_t taskMode = TASK_MODE_RUN_ALL;

// DHT humidity and temp sensor, make sure to connect VCC, and GND to the unit
// additionally the datapin needs a pullup, but driver uses input with pull, so you can avoid, but 
// adding a 10K to the data pin to VCC (+5) can't hurt if you have poor data results
#define DHT_SENSOR_TYPE   DHT_TYPE_11
const int DHT_SENSOR_PIN = 10;
DHT_Async dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);



const int8_t num_tasks = 8; // number of tasks allowed

void (* taskList [ num_tasks ] ) ( void ); //an array of function pointers

////ISR
void Multitasker(){
  
// tracks task are we executing  
static int8_t taskIndex = 0;

// which tasking mode are we in? TASK_MODE_RUN_ALL or TASK_MODE_RUN_SINGLE

if ( taskMode == TASK_MODE_RUN_SINGLE )
    {
    // save starting task
    int8_t taskStartIndex = taskIndex;
      
    // iterate thru task list and find next task to run
    while( !taskList[ taskIndex ] ) //checks if task in index is NULL
        {
        // try next task, and round robin, because of the circular list, that's why we are doing this
        if (++taskIndex >= num_tasks)
          taskIndex = 0;
    
        // test if we have been thru entire list without an active task? //safety to avoid infinite looping
        if ( taskIndex == taskStartIndex )
           {
           // reset task index 
           taskIndex = 0;
    
           // return
           return;        
           } // end if
          
        } // end while
    
    // test if this task is active (should be), if so call it
    if ( taskList[ taskIndex ] )  
      {
      // call the task
      taskList[ taskIndex ]();
    
      // queue up next task
      if (++taskIndex >= num_tasks)
          taskIndex = 0;    
      } // end if
    
    } // end if run single
else
    {
    // run all tasks
    for (int8_t taskIndex = 0; taskIndex < num_tasks; taskIndex++)
        {
        // test if this task is active (should be), if so call it
        if ( taskList[ taskIndex ] )  
          {
          // call the task
          taskList[ taskIndex ]();
        
          } // end if
      
        } // end for taskIndex

    } // end else run all tasks

} // end Multitasker


////FUNCTIONS (TASKS) MUST ALL BE VOID()

void Blink_Task()
{
// This task blinks an LED
static int8_t ledState = 0;
ledState = !ledState; // toggle LED state BY CHNAGING IT
// write LED 
// note: this would be much faster with direct register access, that way we don't call a function
digitalWrite( LED_pin, ledState );

} // end Blink_Task


void buzz_Task(){
  gAnalogValue = analogRead( analog_pin );
if (  gAnalogValue >=500){
  digitalWrite(buzzer_pin, HIGH);
}
else
  digitalWrite(buzzer_pin, LOW);
}

void Print_Task()
{
// This task simply prints to the terminal
static int16_t counter = 0;
// increment counter, and test if time to work
if ( ++counter > 1000 ) 
  {
  // print to serial
  Serial.write("\n\rTick Task");
  // reset counter 
  counter = 0;
  } // end if  
} // end Print_Task



void Analog_Task()
{
// this task reads an analog line with POT attached to it and prints it out
static int16_t counter = 0; 
// increment counter, and test if time to work
if ( ++counter > 100 ) 
    {  
    // This task read the analog input and prints to terminal
    gAnalogValue = analogRead( analog_pin );    
    Serial.write("\n\rPOT input = ");
    Serial.print( gAnalogValue );
    // reset counter
    counter = 0;    
    } // end if

} // end Analog_Task



void Photocell_Task()
{
// this task reads an analog line with photo cell attached to it
static int16_t counter = 0; 
// increment counter, and test if time to work
if ( ++counter > 500 ) 
    {  
    // This task read the analog input and prints to terminal
    float analogValue = 5.0f - (5.0f * (float)(analogRead( photocell_pin ))/1023.0f);
    Serial.write("\n\rPhoto Cell Voltage input = ");
    Serial.println( analogValue );
    // reset counter
    counter = 0;
    } // end if

} // end Photocell_Task


void display_Task(){   //writes numbers on a one dig sev segment display using joystick
static int16_t counter = 0; 

// increment counter, and test if time to work
if ( ++counter > 100 ) 
    {

    // read the position of the analog joystick
    int16_t analogJoystick_X  = analogRead( analogJoystick_Pin_X );
    int16_t analogJoystick_Y  = analogRead( analogJoystick_Pin_Y );

if ( analogJoystick_X >= 1000 ){ //if up, write one
    //FIRST WRITE LOW TO THE REMAINING LEDS (BASICALLY TURN THEM OFF)
  digitalWrite(G, LOW);
  digitalWrite(F, LOW);
  digitalWrite(B, LOW);
  digitalWrite(C, LOW);
  digitalWrite(D, LOW);
  //THEN WRITE HIGH TO THE NECESSARY LEDS
  digitalWrite(A, HIGH);
  digitalWrite(E, HIGH);
  Serial.write("\n upanalogJoystick_X = %d\n", analogJoystick_X);
}
    
if ( analogJoystick_X <= 32 ){ //if down, write three
//FIRST WRITE LOW TO THE REMAINING LEDS (BASICALLY TURN THEM OFF)
digitalWrite(A, LOW);
digitalWrite(E, LOW);
//THEN WRITE HIGH TO THE NECESSARY LEDS
digitalWrite(G, HIGH);
digitalWrite(F, HIGH);
digitalWrite(B, HIGH);
digitalWrite(C, HIGH);
digitalWrite(D, HIGH);
Serial.write("\n downanalogJoystick_X = %d\n", analogJoystick_X);
    } 

if ( analogJoystick_Y >= 1000 ){ //if right, write two
//FIRST WRITE LOW TO THE REMAINING LEDS (BASICALLY TURN THEM OFF)
digitalWrite(A, LOW);
digitalWrite(D, LOW);
//THEN WRITE HIGH TO THE NECESSARY LEDS
digitalWrite(G, HIGH);
digitalWrite(F, HIGH);
digitalWrite(B, HIGH);
digitalWrite(E, HIGH);
digitalWrite(C, HIGH);
Serial.write("\n rightanalogJoystick_Y = %d\n", analogJoystick_Y);
    } 

if ( analogJoystick_Y <= 32){ //if left, write four
//FIRST WRITE LOW TO THE REMAINING LEDS (BASICALLY TURN THEM OFF)
digitalWrite(G, LOW);
digitalWrite(E, LOW);
digitalWrite(C, LOW);
//THEN WRITE HIGH TO THE NECESSARY LEDS
digitalWrite(A, HIGH);
digitalWrite(B, HIGH);
digitalWrite(F, HIGH);
digitalWrite(D, HIGH);
Serial.write("\n leftanalogJoystick_Y = %d\n", analogJoystick_Y);
}
    // reset counter 
    counter = 0;

    } // end if
}
/////////////DHT TEPERSATURE SEPERATE, CHECK EXAMPLES
bool DHT_Measure( float *temperature, float *humidity )
{
/*
 * Poll for a measurement, keeping the state machine alive.  Returns
 * true if a measurement is available.
 */
static unsigned long measurement_timestamp = millis( );

/* Measure once every n seconds. */
if( millis( ) - measurement_timestamp > 1000ul )
  {
  if( dht_sensor.measure( temperature, humidity ) == true )
    {
    measurement_timestamp = millis( );
    return( true );
    } // end if
  } // end if

  return( false );
  
} // end DHT_Measure

////////////////////////////////////////////////////////////////////////////////////////

void setup() 
{
// the setup function runs once when you press reset or power the board  

// initialize serial port
Serial.begin(115200);
Serial.write( "\n\rSetup.\n\r" );

// setup GPIO pins
pinMode( LED_pin,    OUTPUT );
pinMode(buzzer_pin, OUTPUT);
// not really needed to set analog pins to input, but more robust
pinMode( analog_pin, INPUT );
pinMode( photocell_pin, INPUT );

// analog joystick
pinMode(analogJoystick_Pin_X,  INPUT);
pinMode(analogJoystick_Pin_Y,  INPUT);

//sev segment display pins
pinMode(A, OUTPUT);
pinMode(B, OUTPUT);
pinMode(C, OUTPUT);
pinMode(D, OUTPUT);
pinMode(F, OUTPUT);
pinMode(G, OUTPUT);
pinMode(E, OUTPUT);

// set up task list
taskList [ 0 ]  = Blink_Task;
taskList [ 1 ]  = Print_Task;
taskList [ 2 ]  = Analog_Task;
taskList [ 3 ]  = display_Task;
taskList [ 4 ]  = buzz_Task;
taskList [ 5 ]  = Photocell_Task;
taskList [ 6 ]  = NULL;
taskList [ 7 ]  = NULL;

// set up interrupt with TimerOne API, notice it tries match the arduino external interrupt API with attachInterrupt()

// This calls sets the timer count in microseconds
// set to 1ms
Timer1.initialize( 1000 ); // 1 ms = 1000 micro seconds
Timer1.attachInterrupt( Multitasker ); 

} // end setup

////////////////////////////////////////////////////////////////////////////////////////

void loop() 
{
// do something in main loop()...

// Measure temperature and humidity.  If the function returns true, then a measurement is available
float temperature;
float humidity;

if( DHT_Measure( &temperature, &humidity ) == true )
  {
  Serial.println( "T = " );
  Serial.print( temperature, 1 );
  Serial.print( " deg. C, H = " );
  Serial.print( humidity, 1 );
  Serial.println( "%" );
  } // end if


} // end loop
