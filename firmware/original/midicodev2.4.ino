//update with turbo mode

//5-11-2022 started turbo mode, need to test release button, and speed adjustment (20ms to 200? under shift test out the 4th knob?)
//maybe, just MAYBE add lcd screen display

/*

*/
#define _shiftButton '0'

#include<Encoder.h>
//#include<Keypad.h>
#include<MIDI.h>
#include<OneButton.h>
#include <Adafruit_NeoPixel.h>
MIDI_CREATE_DEFAULT_INSTANCE();
//pin definition
//(DT,CLK)
//encoder press ground is 0
//Encoder enc0(PIN_D0, PIN_D1);
int encButton0 = PIN_D2;
//Encoder enc1(PIN_D3, PIN_D4);
int encButton1 = PIN_D5;
//Encoder enc2(PIN_B4, PIN_B5);
int encButton2 = PIN_B6;
//Encoder enc3(PIN_B1, PIN_B2);
int encButton3 = PIN_B3;

Encoder encArray[4] = { Encoder(PIN_D0, PIN_D1), Encoder (PIN_D6, PIN_D7),  Encoder(PIN_B4, PIN_B5), Encoder (PIN_B1, PIN_B2)};//save encoders as array

int pinStickX = PIN_F0;
int pinStickY = PIN_F1;
int pinStickButton = PIN_F2;//pressed state is 0
int pinVSEN = PIN_F3; //checking battery voltage
//int pinVLED[4] = {PIN_F4, PIN_F5, PIN_F6, PIN_F7}; //4 LEDs for battery level
int pinVLED[4] = {PIN_A0, PIN_A1, PIN_A2, PIN_A3};        //4 LEDs for battery level
//int pinModelLed = PIN_B6;
int pinModelLed = PIN_B0;  //made changes，PIN_B6-->PIN_B0

const byte ROWS = 6; //6 rows
const byte COLS = 4; //4 columns

char keys[ROWS][COLS] = {
  //button 0 is shift, 1-7 are the 24mm side buttons，order and value can't be changed
  //make sure to assemble buttons according to this order
  //{_shiftButton, '1', '2', '3'},
  //{'4', '5', '6', '7'},
  //{'A', 'B', 'C', 'D'},
  //{'E', 'F', 'G', 'H'},
  //{'I', 'J', 'K', 'L'},
  //{'M', 'N', 'O', 'P'},

  {'1', '2', '3','4'},
  {'5', '6', '7',_shiftButton},
  {'M', 'I', 'E', 'A'},
  {'N', 'J', 'F', 'B'},
  {'O', 'K', 'G', 'C'},
  {'P', 'L', 'H', 'D'},
};
byte padVal[ROWS][COLS];
byte rowPins[ROWS] = {PIN_E0, PIN_E1, PIN_C0, PIN_C1, PIN_C2, PIN_C3}; //row pin definitions
byte colPins[COLS] = {PIN_C4, PIN_C5, PIN_C6, PIN_C7}; //column pin definitions

//Keypad keypad = Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS );//button matrix example
String msg;//save button message: press, release, hold, blank, this program only keeps press and release

int model = 0; //default as BeatBox Mode, model=1:MIDI Controller Mode model2:

bool shiftPressed = false;//shift default depressed


int encOldVal[4]  = {0};//initialize encoder value as 0
int velocity = 127; //noteOn message for cc buttons
int noteStep = 0; //noteStep used for shifting midi range for 30mm buttons, used when model = 1 (midi controller mode)
int oldXaxis = 0; //old value for X axis
int oldYaxis = 0; //old value for Y axis

int pinButton[5] = {encButton0, encButton1, encButton2, encButton3, pinStickButton}; //pins for joystick/encoder pushbuttons
int oldButtonVal[5] = {0}; //old value for joystick/encoder pushbuttons

//LED Definitions
int LED_PIN = PIN_D4;
int LED_COUNT = 12;
int maxBright = 50;
int bright = 0;
int choice = 0;
bool dim = false;
int r = 255;
int g = 255;
int b = 255;
int ledCounter = 0;
int ledFadeCounter = 0;
int ledCycle = 50;
bool ledActivated = false;
int ledMode = 0;
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

bool turboOn = false;
int turboCount = 50;

void setup() {

  for (int i = 0; i < 5; i++) {
    pinMode(pinButton[i], INPUT_PULLUP);
  }
  for (int i = 0; i < 4; i++) {
    pinMode(pinVLED[i], OUTPUT);
  }

  for (size_t i = 0; i < 4; i++)
  {
    pinMode(colPins[i], OUTPUT);
    digitalWrite(colPins[i], 1);
  }
  for (size_t i = 0; i < 6; i++)
  {
    pinMode(rowPins[i], INPUT_PULLUP);
  }
  //initialize 30mm buttons
  for (size_t i = 0; i < 4; i++)
  {
    for (size_t j = 0; j < 6; j++)
    {
      padVal[j][i] = 1;
    }
  }

  pinMode(pinModelLed, OUTPUT);
  for (int i = 0; i < 4; i++)   //changed
  {
      digitalWrite(pinVLED[i], 1);   //turn the light off first, otherwise will blink when powered
  } 
  strip.begin();
  strip.show();
  strip.setBrightness(bright);
  MIDI.begin(4);//initialize midi and monitor channel 4
  Serial.begin(115200);

}



void loop()
{
  for (size_t i = 0; i < 4; i++)
  {
    digitalWrite(colPins[i], 0);
    for (size_t j = 0; j < 6; j++)
    {
      int state = digitalRead(rowPins[j]);
      if (state != padVal[j][i])
      {
        delay(2);
        state = digitalRead(rowPins[j]);

        if (state != padVal[j][i])
        {

          if (state == 0)
          {
            keyPressed(keys[j][i], j, i);
          }
          else if (state == 1)
          {
            keyReleased(keys[j][i]);
          }
          String str = state == 0 ? "p" : "r";
          padVal[j][i] = state;
        }
      }
    }
    digitalWrite(colPins[i], 1);
  }
  
    checkButton();
    checkVoltage();
    checkJoyStick();
    checkEncoder();
    checkModelLed();
    checkRGB();
    
}

  //    Serial.println(encArray[1].read());

void checkRGB() {

  if(bright < 0)
  {
    dim = false;
    bright = 0;
    r = random(0, 255);
    g = random(0, 255);
    b = random(0, 255);
  }

  if(bright >= maxBright)
  {
    dim = true;
  }

  if(ledCounter == ledCycle)
  {
    ledCounter = 0;
    ledActivated = false;
  }

  if(!ledActivated)
  {
    strip.setBrightness(bright);
    strip.fill(strip.Color(r, g, b));
    strip.show();

    if(ledFadeCounter % 50 == 0)
    {
      if(!dim)
      {
        bright = bright + 1;
      }

      else if (dim)
      {
        bright = bright - 1;
      }

      ledFadeCounter = 1;
    }

    ledFadeCounter++;

  }

  else if (ledActivated)
  {
    strip.setBrightness(maxBright);
    if(ledMode == 0)
    {
      strip.fill(strip.Color(93, 230, 211));
    }
    else if (ledMode == 1)
    {
      strip.fill(strip.Color(255, 255, 0));
    }

    strip.show();
    ledCounter++;
  }

  
 
}

//function: send midi messages depending on encoder turning left or right
//ps: will need to differentiate model 0 and model 1
void checkEncoder() {

  for (int i = 0; i < 4; i++) {

    int val = encArray[i].read();
    /*
      Serial.print("i:");
      Serial.print(i);
      Serial.print("  val:");
      Serial.println(val);
    */
    //if equal then no change was made, continue to next loop
    if (val == encOldVal[i]) {
      continue;
    }


    if (model == 1) {
      int data = val; //value to send out
      if (val < 0) {
        data = 0;

      } else if (val > 127) {
        data = 127;
      }

      int ccOffset = 0; //offset cc when shift is pressed
      //if (shiftPressed)ccOffset = 4;

      if(!turboOn)
      {
        usbMIDI.sendControlChange(75 + i + ccOffset, data, 1);
        /*Serial.print("cc:");
        Serial.print(75 + i + ccOffset);
        Serial.print("  Data:");
        Serial.println(data);*/
      }

      else if(turboOn)
      {
        if(i == 3)
          turboCount = data+20;
        
      }
      
      encArray[i].write(data);
      encOldVal[i] = data;
    }
    else if (model == 0) {
      //turning right
      if (val > encOldVal[i]) {
        usbMIDI.sendControlChange(75 + i, 127, 1);
        /*Serial.print("cc:");
          Serial.print(75 + i );
          Serial.print("  Data:");
          Serial.println(127);*/
      }
      //turning left
      else if (val < encOldVal[i]) {
        usbMIDI.sendControlChange(75 + i, 0, 1);
        /*Serial.print("cc:");
          Serial.print(75 + i );
          Serial.print("  Data:");
          Serial.println(0);*/
      }
      encOldVal[i] = val;
    }
  }
}

//function for button press
//send midi messages according to button press output
//value: key value
void keyPressed(char key, int j, int i) {
  if (key == _shiftButton) {
    
    shiftPressed = true;

  }

  //mode change
  if (shiftPressed == true && digitalRead(pinStickButton) == 0) {
    //if model is 0, change to 1
    model = ((model == 0) ? 1 : 0);
  }
  //model change done-----------------
  if (model == 1) {
    if (key <= '7' && key >= '1') {
      if (!shiftPressed) {
        usbMIDI.sendNoteOn(key - 45, velocity, 1); //changed here to use midi notes instead
        //usbMIDI.sendControlChange(30 + key - '1', 127, 1);
      }
      else {
        noteStep = key - '1';
      }
    }
    else if (key <= 'P' && key >= 'A') {    //adjust this line for turbo, duh

      if(!shiftPressed)
      {
        usbMIDI.sendNoteOn(key - 'A' + 20 + noteStep * 16, velocity, 1);
        ledActivated = true;
        if((key % 2) == 0)
          ledMode = 0;
        else
          ledMode = 1;
      }

      if(shiftPressed)
      {
        turboOn = true;
        while(turboOn)
        {
          usbMIDI.sendNoteOn(key - 'A' + 20 + noteStep * 16, velocity, 1);
          usbMIDI.sendNoteOff(key - 'A' + 20 + noteStep * 16, velocity, 1);

          ledActivated = true;
          if((key % 2) == 0)
              ledMode = 0;
          else
              ledMode = 1;

          //delay(50);

          for(int i = 0; i < turboCount; ++i)
          {
            delay(1);
            checkEncoder();
          }
          //keyReleased(_shiftButton);

          digitalWrite(colPins[3], 0);
          //i is column 0-3, j is row 0-5

          //check shift button state
          int state = digitalRead(rowPins[1]);
          if (state != padVal[1][3])
             {
                
                if (state == 1)
                {
                   keyReleased(keys[1][3]);
                }
                  String str = state == 0 ? "p" : "r";
                  padVal[1][3] = state;
             }

          digitalWrite(colPins[3], 1);

        }
        
        }
      }
      
      

        //keyReleased(keys[j][i]);
        
    
  } else if (model == 0) {
    if (key == _shiftButton) {
      usbMIDI.sendControlChange(43, 127, 1);
    }
    //pressed 7*24mmButton
    else if (key <= '7' && key >= '1') {
      usbMIDI.sendControlChange(key - '1' + 30, 127, 1);
    } else if (key <= 'P' && key >= 'A') {
      usbMIDI.sendNoteOn(key - 'A' + 52, velocity, 1);
      ledActivated = true;
      if((key % 2) == 0)
        ledMode = 0;
      else
        ledMode = 1;
    }
  }
}

//function for button release
//release MIDI signals based on button release
//using key values
void keyReleased(char key) {
  if (key == _shiftButton) {
    shiftPressed = false;
    turboOn = false;

  }
  if (model == 1) {
    if (key <= '7' && key >= '1') {
      if (!shiftPressed) {
        usbMIDI.sendNoteOff(key - 45, velocity, 1); //changed here to use midi notes instead
        //usbMIDI.sendControlChange(30 + key - '1', 0, 1);
        /*Serial.print("cc:");
          Serial.print(30 + key - '1' );
          Serial.print("  Data:");
          Serial.println(0);*/
      }
    }
    else if (key <= 'P' && key >= 'A') {
      usbMIDI.sendNoteOff(key - 'A' + 20 + noteStep * 16, velocity, 1);
      /*Serial.print("noteOff:");
        Serial.print(key - 'A' + 20 + noteStep * 16 );
        Serial.print("  vel:");
        Serial.println(velocity);*/
    }

  }
  else if (model == 0) {
    if (key == _shiftButton) {
      usbMIDI.sendControlChange(43, 0, 1);
      /*Serial.print("cc:");
        Serial.print(30 + key - '1' );
        Serial.print("  Data:");
        Serial.println(0);*/

    }
    //pressed 7*24mmButton
    else if (key <= '7' && key >= '1') {
      usbMIDI.sendControlChange(key - '1' + 30, 0, 1);
      /*Serial.print("cc:");
        Serial.print(key - '1' + 30 );
        Serial.print("  Data:");
        Serial.println(0);*/
    }  else if (key <= 'P' && key >= 'A') {
      usbMIDI.sendNoteOff(key - 'A' + 52, velocity, 1);
      /*Serial.print("noteOff:");
        Serial.print(key - 'A' + 52);
        Serial.print("  vel:");
        Serial.println(velocity);*/
    }
  }
}

//function: check if joystick was moved, and send out midi cc values
//ps: model0 and 1 have the same functionalities, joystick and encoder buttons are grouped together
void checkJoyStick() {

  //X axis
  int x = analogRead(pinStickX);
  //move joystick after the value exceeds 8 to eliminate accidental movement
  if (abs(x - oldXaxis) > 8) {
    oldXaxis = x;//update old value
    x = map(x, 0, 1023, 0, 127);
    //controlNumber，controlValue,channel
    //usbMIDI.sendControlChange(73, x, 1);

    //x = map(x, 0, 1023, 0, 151);  

    
        usbMIDI.sendControlChange(73, x, 1);
    
  }

  //Y axis
  int y = analogRead(pinStickY);
  //move joystick after the value exceeds 8 to eliminate accidental movement
  if (abs(y - oldYaxis) > 8) {
    oldYaxis = y;//update old value
    y = map(y, 0, 1023, 0, 127);
    //y = map(y, 0, 1023, 0, 151);

    
        usbMIDI.sendControlChange(74, y, 1);
    
    //controlNumber，controlValue,channel
  }
}

//function: send out midi cc depending on if buttons are pressed, only send message once after change
//ps: model1 and 0 have the same functions
void checkButton() {
  for (int i = 0; i < 5; i++) {
    int bstate = digitalRead(pinButton[i]);
    
    if (bstate != oldButtonVal[i]) {
      oldButtonVal[i] = bstate;
      int val = bstate * (-127) + 127; //release 0、 pressed 127, bstate = 1 release, 0 pressed
      if (i != 4) {

        if(model == 0)
        {
          /*if (shiftPressed) {//v1.4 addition
            usbMIDI.sendControlChange(44 + i, val, 1);
          }
          else {*/
            usbMIDI.sendControlChange(39 + i, val, 1);
          //}
        }

        else if(model == 1){  //model 1 sends out midi note signals instead, note 11-14, with shift note 16-19

          if (bstate == 0)
          {
            if (!shiftPressed)
              usbMIDI.sendNoteOn(i + 11, velocity, 1);

            else
              usbMIDI.sendNoteOn(i + 16, velocity, 1);
          }

          else
          {
            if (!shiftPressed)
              usbMIDI.sendNoteOff(i + 11, velocity, 1);

            else
              usbMIDI.sendNoteOff(i + 16, velocity, 1);
            
          }
        }
        
      }
      else {
        if (shiftPressed != true) {
          
          if (model == 0)  //model 0 sends out cc signal
            usbMIDI.sendControlChange(37, val, 1);

          else if (model == 1) {  //model 1 sends out midi note 15 signal

            if (bstate == 0)
              usbMIDI.sendNoteOn(i + 11, velocity, 1);

            else if (bstate == 1)
              usbMIDI.sendNoteOff(i + 11, velocity, 1);
            
          }
            
        }
        //joystick button and shift pressed together changes model
        else {
          if (bstate == 1)
            model = ((model == 0) ? 1 : 0);
        }
      }
    }
  }
}

//function: checking battery voltage, lighting different LEDs according to voltage
//ps:max=4v
/*
void checkVoltage() {
  int checkList[4] = {613, 682, 750, 797};// x=v/12*4/5*1023

  int vData = analogRead(pinVSEN); 

  for (int i = 0; i < 4; i++) {
    int val = ((vData > checkList[i]) ? 1 : 0 );
    digitalWrite(pinVLED[i], val);
  }
}
*/

//changes are made since at border values lights will blink
void checkVoltage() {
  static int last_vData = 0;
  static int vData_valid_count = 0;
  int checkList[4] = {613, 682, 750, 797};// x=v/12*4/5*1023

  int vData = analogRead(pinVSEN); //reading voltage checking pin's simulation value

  if(vData > last_vData)
  {
       if(vData-last_vData > 3)  //effective data
       {
          vData_valid_count++;
          if(vData_valid_count > 2000)
          {
              vData_valid_count = 0;
              last_vData = vData;
              for (int i = 0; i < 4; i++) 
              {
                  int val = ((vData > checkList[i]) ? 0 : 1 );
                  digitalWrite(pinVLED[i], val);
              }
          }
       }
       else
       {
            vData_valid_count = 0;
       }
  }
  else 
  {
        if(last_vData - vData > 3)  //effective data
       {
          vData_valid_count++;
          if(vData_valid_count > 2000)
          {
              last_vData = vData;
              vData_valid_count = 0;
              for (int i = 0; i < 4; i++) 
              {
                  int val = ((vData > checkList[i]) ? 0 : 1 );
                  digitalWrite(pinVLED[i], val);
              }
           }
       }
       else
       {
            vData_valid_count = 0;
       }
  }
 }
 

//function: LED lit when model = 1
void checkModelLed() {
  digitalWrite(pinModelLed, model);//turn LED on or off
}
