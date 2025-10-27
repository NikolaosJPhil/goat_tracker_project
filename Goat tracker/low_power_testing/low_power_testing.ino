#include <avr/sleep.h>
#include <avr/wdt.h>
#include <EEPROM.h>


void sleep8s(){
  //All credit for this function to this nerd:
  //https://www.gammon.com.au/power

  // disable ADC
  ADCSRA = 0;
  // clear various "reset" flags
  MCUSR = 0;     
  // allow changes, disable reset
  WDTCSR = bit (WDCE) | bit (WDE);
  // set interrupt mode and an interval 
  WDTCSR = bit (WDIE) | bit (WDP3) | bit (WDP0);   
  //wdt_reset();  
  wdt_reset();// pat the dog

  set_sleep_mode (SLEEP_MODE_PWR_DOWN);  
  noInterrupts ();           // timed sequence follows
  sleep_enable();

  // turn off brown-out enable in software
  MCUCR = bit (BODS) | bit (BODSE);
  MCUCR = bit (BODS); 
  interrupts();// guarantees next instruction executed
  sleep_cpu();  
  
  // cancel sleep as a precaution
  sleep_disable();
}

// should return true when the tally >= input
bool updateAndCheckSleepTally(int tallyShouldReturnTrue){
  // This needs to use persistent memory, through the arduino's EEPROM
  // For now, only using the first ~250 bytes for simplicity's sake. 
  // Should replace with an algorythm which calculates the optimal pattern to distribute updates across all addresses to distribute damage evenly.

  if(tallyShouldReturnTrue > 255){
    tallyShouldReturnTrue = 255;
  }

  EEPROM.begin();
  int tally_addr = EEPROM.read(0);
  int tally = EEPROM.read(tally_addr);

  // Just check for some edge cases. Tally should be between 1 and the desired return quantity. If this returns true, something odd happened.
  if(tally_addr == 255 || tally == 0){
    tally_addr = 1;
    tally = 1;
    EEPROM.update(0, tally_addr);
    EEPROM.update(tally_addr, 1);
  }

  if(tally >= tallyShouldReturnTrue){
    tally_addr += 1;

    if(tally_addr >= 255){
      tally_addr = 1;
    }
    EEPROM.update(0, tally_addr);
    EEPROM.update(tally_addr, 1);
    EEPROM.end();
    return true;
  }
  else{
    EEPROM.update(tally_addr, tally + 1);
  }

  EEPROM.end();

  return false;
}

void reset_eeprom(){
  for(int i = 0; i < EEPROM.length(); i++){
    EEPROM.update(i, 255);
  }
}

bool is_eeprom_writing(){
  return EECR & (1 << EEPE);
}

void blink_builtin_LED(int n_blinks, int interval_millis, int duration_millis){
  for(int i = n_blinks; i > 0; i -= 1){
      delay(interval_millis);
      digitalWrite(LED_BUILTIN, HIGH);
      delay(duration_millis);
      digitalWrite(LED_BUILTIN, LOW);
    }
}



void setup() {
  // put your setup code here, to run once: <-- per wake-up
  pinMode(LED_BUILTIN, OUTPUT);

  // Just connect pin 7 & 8 to reset the memory stuff
  pinMode(7, OUTPUT);
  pinMode(8, INPUT);

  // Uncomment and run to reset the persistent tally values during testing
  //  reset_eeprom();
  //  digitalWrite(LED_BUILTIN, HIGH);
  //  delay(50000);
}

void loop() {

  // PIN 8 USUALLY HAS RESIDUAL CHARGE. CONNECT PIN 8 TO GND OR COMMENT THIS OUT TO PREVENT ACCIDENTAL EEPROM RESETS
  digitalWrite(7, HIGH);
  if(digitalRead(8)){
     reset_eeprom();
     blink_builtin_LED(12, 50, 50);
  }

  int number_of_8s_intervals = 3;

  if(updateAndCheckSleepTally(number_of_8s_intervals)){
    
    int pointer = EEPROM.read(0);
    int tally = EEPROM.read(pointer);    

    int blink_length = 300;
    //This just blinks the light to test the persistent memory tally system every time it exits sleep
    blink_builtin_LED(pointer, blink_length, blink_length);
    delay(blink_length * 3);
    blink_builtin_LED(tally, blink_length, blink_length);

  }

  while(is_eeprom_writing()){
    delay(1);
  }

  digitalWrite(LED_BUILTIN, LOW);
  sleep8s();

}
