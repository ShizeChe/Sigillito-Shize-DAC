#include <SPI.h>
#include "CommandLine.h"


 // Here Define pinout, reset, clr, ldac, and sync pins are shared. the chXsync pins are used as the chip select. i.e. the serial commands go to all DACs on the 8 channel board and we select which chip is supposed to read in the data by toggling the sync pins. 
// board 1: channels 1-8
// ldac1 is defined in CommandLine.h
const int clr1 = 12;
const int rst1 = 11;
const int ch1sync = 10;
const int ch2sync = 9;
const int ch3sync = 8;
const int ch4sync = 7;
const int ch5sync = 6;
const int ch6sync = 5;
const int ch7sync = 4;
const int ch8sync = 3;

//const int ldac2 = 36;
//const int clr2 = 37;
//const int rst2 = 38;
const int ch9sync = 31;
const int ch10sync = 35;
const int ch11sync = 37;
const int ch12sync = 39;
const int ch13sync = 41;
const int ch14sync = 43;
const int ch15sync = 45;
const int ch16sync = 47;

//const int ldac3 = 33;
//const int clr3 = 34;
//const int rst3 = 35;
const int ch17sync = 2;
const int ch18sync = 20;
const int ch19sync = 21;
const int ch20sync = 23;
const int ch21sync = 25;
const int ch22sync = 27;
const int ch23sync = 29;
const int ch24sync = 33;

const int syncpin = 24;
const int triggerpin = 22;
const int clockdivider = 84/4; // due has 84MHz clock, div by 21 gives 4MHz clock rate which is reasonable
const int syncpinout = 30; // SPI requires a sync pin but the due only allows you to initialize up to 3 devices, so we manually set the sync bit and this syncpinout pin is an unnecessary pin that we will ignore.

// --- Marker DIO pins for pulse table outputs ---
const int marker1pin = 14;
const int marker2pin = 15;
const int marker3pin = 16;
const int marker4pin = 17;

// --- NEW: Programmable dwell offset (minimum dwell overhead in microseconds) ---
// This is the minimum time overhead for a setDACvoltage call. All dwell times
// are reduced by this offset. If (dwell - dwellOffset) < 0, no delay is applied.
// dwellOffset is defined in CommandLine.h

// allChannelDwellOffset is defined in CommandLine.h

const double bank1prail = 9.991719;
const double bank1nrail = -9.991907;
const double bank2prail = 9.991719;
const double bank2nrail = -9.991907;
const double bank3prail = 9.991719;
const double bank3nrail = -9.991907;


double ch1voltage = 0;
const double ch1positivemax = bank1prail;
const double ch1negativemax = bank1nrail;

double ch2voltage = 0;
const double ch2positivemax = bank1prail;
const double ch2negativemax = bank1nrail;

double ch3voltage = 0;
const double ch3positivemax = bank1prail;
const double ch3negativemax = bank1nrail;

double ch4voltage = 0;
const double ch4positivemax = bank1prail;
const double ch4negativemax = bank1nrail;

double ch5voltage = 0;
const double ch5positivemax = bank1prail;
const double ch5negativemax = bank1nrail;

double ch6voltage = 0;
const double ch6positivemax = bank1prail;
const double ch6negativemax = bank1nrail;

double ch7voltage = 0;
const double ch7positivemax = bank1prail;
const double ch7negativemax = bank1nrail;

double ch8voltage = 0;
const double ch8positivemax = bank1prail;
const double ch8negativemax = bank1nrail;

double ch9voltage = 0;
const double ch9positivemax = bank2prail;
const double ch9negativemax = bank2nrail;

double ch10voltage = 0;
const double ch10positivemax = bank2prail;
const double ch10negativemax = bank2nrail;

double ch11voltage = 0;
const double ch11positivemax = bank2prail;
const double ch11negativemax = bank2nrail;

double ch12voltage = 0;
const double ch12positivemax = bank2prail;
const double ch12negativemax = bank2nrail;

double ch13voltage = 0;
const double ch13positivemax = bank2prail;
const double ch13negativemax = bank2nrail;

double ch14voltage = 0;
const double ch14positivemax = bank2prail;
const double ch14negativemax = bank2nrail;

double ch15voltage = 0;
const double ch15positivemax = bank2prail;
const double ch15negativemax = bank2nrail;

double ch16voltage = 0;
const double ch16positivemax = bank2prail;
const double ch16negativemax = bank2nrail;

double ch17voltage = 0;
const double ch17positivemax = bank3prail;
const double ch17negativemax = bank3nrail;

double ch18voltage = 0;
const double ch18positivemax = bank3prail;
const double ch18negativemax = bank3nrail;

double ch19voltage = 0;
const double ch19positivemax = bank3prail;
const double ch19negativemax = bank3nrail;

double ch20voltage = 0;
const double ch20positivemax = bank3prail;
const double ch20negativemax = bank3nrail;

double ch21voltage = 0;
const double ch21positivemax = bank3prail;
const double ch21negativemax = bank3nrail;

double ch22voltage = 0;
const double ch22positivemax = bank3prail;
const double ch22negativemax = bank3nrail;

double ch23voltage = 0;
const double ch23positivemax = bank3prail;
const double ch23negativemax = bank3nrail;

double ch24voltage = 0;
const double ch24positivemax = bank3prail;
const double ch24negativemax = bank3nrail;






#define AD5791_NOP 0 // No operation (NOP).
#define AD5791_REG_DAC 1 // DAC register.
#define AD5791_REG_CTRL 2 // Control register.




#define AD5791_REG_CLR_CODE 3 // Clearcode register.
#define AD5791_CMD_WR_SOFT_CTRL 4 // Software control register(Write only).


// define chip resolution based on the dac type. we will be using the AD5791 and AD5781 chips so feel free to hard-code the resolution. Ultimately we will use the 20-bit dacs, but our first prototype will use the 18 bit dacs since they are more readily available and much cheaper.
typedef enum {
ID_AD5760,
ID_AD5780,
ID_AD5781,
ID_AD5790,
ID_AD5791,
} AD5791_type;
 
struct ad5791_chip_info {
unsigned int resolution;
};
static const struct ad5791_chip_info ad5791_chip_info[] = {
[ID_AD5760] = {
.resolution = 16,
},
[ID_AD5780] = {
.resolution = 18,
},
[ID_AD5781] = {
.resolution = 18,
},
[ID_AD5790] = {
.resolution = 20,
},
[ID_AD5791] = {
.resolution = 20,
}
};
 
AD5791_type act_device;
 
/* Maximum resolution */
#define MAX_RESOLUTION 20 // 20 for AD5791, 18 for AD5781
/* Register Map */
#define AD5791_NOP 0 // No operation (NOP). used when reading values
#define AD5791_REG_DAC 1 // DAC register address.
#define AD5791_REG_CTRL 2 // Control register address.
#define AD5791_REG_CLR_CODE 3 // Clearcode register address.
#define AD5791_CMD_WR_SOFT_CTRL 4 // Software control register (Write only).
/* Input Shift Register bit definition. */
#define AD5791_READ (1ul << 23) // there are 24 bits to a command and if the command starts with a 1 we are reading
#define AD5791_WRITE (0ul << 23) // 24 bit command starts with a 0 so we are writing
#define AD5791_ADDR_REG(x) (((unsigned long)(x) & 0x7) << 20) // send 3 bit address shifted over by 20 bits 0x7 = 0b111
/* Control Register bit Definition */
#define AD5791_CTRL_LINCOMP(x) (((x) & 0xF) << 6) // Linearity error compensation. Our reference span is 20V so we eventually want to send 0b1100
#define AD5791_CTRL_SDODIS (0 << 5) // SDO pin enable/disable control.
#define AD5791_CTRL_BIN2SC (1 << 4) // DAC register coding selection.
#define AD5791_CTRL_DACTRI(x) (((x) & 0xF) << 3)  // DAC tristate control. If in tristate, the dac output is grounded (references are disconnected and there is a 6kOhm resistor to ground)
#define AD5791_CTRL_OPGND (1 << 2) // Output ground clamp control.
#define AD5791_CTRL_RBUF (1 << 1) // Output amplifier configuration control. We have an external amplifier on the board so this should be set to 1.
/* Software Control Register bit definition */
#define AD5791_SOFT_CTRL_RESET (1 << 2) // RESET function.
#define AD5791_SOFT_CTRL_CLR (1 << 1) // CLR function.
#define AD5791_SOFT_CTRL_LDAC (1 << 0) // LDAC function.
/* DAC OUTPUT STATES */
#define AD5791_OUT_NORMAL 0x0
#define AD5791_OUT_CLAMPED_6K 0x1
#define AD5791_OUT_TRISTATE 0x2

 
void setup(){

  SerialUSB.begin(250000); // in the end we won't need serial but it is useful for debugging.
  SPI.begin(syncpinout); // begin SPI
  SPI.setClockDivider(syncpinout, clockdivider); // set clock rate
  SPI.setDataMode(SPI_MODE1); // toggle phase between data bits and clock. should be mode 1 for ADI chips
  SPI.setBitOrder(MSBFIRST); // bit ordering for communication.

 // setup pins
  pinMode(rst1, OUTPUT);
  pinMode(clr1  , OUTPUT);
  pinMode(ldac1 , OUTPUT);

  pinMode(syncpin, OUTPUT);
  pinMode(ch1sync, OUTPUT);
  pinMode(ch2sync, OUTPUT);
  pinMode(ch3sync, OUTPUT);
  pinMode(ch4sync, OUTPUT);
  pinMode(ch5sync, OUTPUT);
  pinMode(ch6sync, OUTPUT);
  pinMode(ch7sync, OUTPUT);
  pinMode(ch8sync, OUTPUT);
  pinMode(ch9sync, OUTPUT);
  pinMode(ch10sync, OUTPUT);
  pinMode(ch11sync, OUTPUT);
  pinMode(ch12sync, OUTPUT);
  pinMode(ch13sync, OUTPUT);
  pinMode(ch14sync, OUTPUT);
  pinMode(ch15sync, OUTPUT);
  pinMode(ch16sync, OUTPUT);
  pinMode(ch17sync, OUTPUT);
  pinMode(ch18sync, OUTPUT);
  pinMode(ch19sync, OUTPUT);
  pinMode(ch20sync, OUTPUT);
  pinMode(ch21sync, OUTPUT);
  pinMode(ch22sync, OUTPUT);
  pinMode(ch23sync, OUTPUT);
  pinMode(ch24sync, OUTPUT);

  // Marker DIO pins
  pinMode(marker1pin, OUTPUT);
  pinMode(marker2pin, OUTPUT);
  pinMode(marker3pin, OUTPUT);
  pinMode(marker4pin, OUTPUT);
  digitalWrite(marker1pin, LOW);
  digitalWrite(marker2pin, LOW);
  digitalWrite(marker3pin, LOW);
  digitalWrite(marker4pin, LOW);

  attachInterrupt(triggerpin, triggerISR, RISING);
  triggerISRramp.armed = false;

 // reset dac by toggling /clr and /reset bits leaving them in the HIGH state for programming.
  digitalWrite(ldac1,LOW);
  digitalWrite(clr1,LOW);
  digitalWrite(rst1,LOW);
  digitalWrite(clr1,HIGH);
  digitalWrite(rst1,HIGH);
  ldacIdle(); // LDAC idles HIGH from here on; every output update ends with ldacPulse()
  rebuildSyncDwellLUT(); // dwell offsets for 0..24 channels loaded, from the two calibration values
 

 long oldCtrl = (AD5791_CTRL_LINCOMP(3) | AD5791_CTRL_SDODIS | AD5791_CTRL_BIN2SC | AD5791_CTRL_RBUF | AD5791_OUT_NORMAL); // construct command to send
 // on second iteration of code try parallel programming of dac values. should be as simple as defining a program all function that toggles all of the channel select pins. not sure if there will be problems with current draw.
 long status1 = AD5791_SetRegisterValue(1, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status2 = AD5791_SetRegisterValue(2, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status3 = AD5791_SetRegisterValue(3, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status4 = AD5791_SetRegisterValue(4, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status5 = AD5791_SetRegisterValue(5, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status6 = AD5791_SetRegisterValue(6, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status7 = AD5791_SetRegisterValue(7, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status8 = AD5791_SetRegisterValue(8, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status9 = AD5791_SetRegisterValue(9, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status10 = AD5791_SetRegisterValue(10, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status11 = AD5791_SetRegisterValue(11, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status12 = AD5791_SetRegisterValue(12, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status13 = AD5791_SetRegisterValue(13, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status14 = AD5791_SetRegisterValue(14, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status15 = AD5791_SetRegisterValue(15, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status16 = AD5791_SetRegisterValue(16, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status17 = AD5791_SetRegisterValue(17, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status18 = AD5791_SetRegisterValue(18, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status19 = AD5791_SetRegisterValue(19, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status20 = AD5791_SetRegisterValue(20, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status21 = AD5791_SetRegisterValue(21, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status22 = AD5791_SetRegisterValue(22, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status23 = AD5791_SetRegisterValue(23, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 long status24 = AD5791_SetRegisterValue(24, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to tdo this the first time we loop.
 delay(10);
 
} 

long AD5791_SetRegisterValue(int channel, unsigned char registerAddress, unsigned long registerValue) {
  if (channel < 1 || channel > 24) return -1;  // invalid channel: no chip select to drive
  if (registerAddress == AD5791_REG_DAC) {      // remember what is in this channel's DAC register (see dacShadow)
    dacShadow[channel] = registerValue;
    dacShadowValid |= 1UL << (channel - 1);
  }
  unsigned char writeCommand[3] = {0, 0, 0};
  unsigned long spiWord = 0;
  char status = 0;
  int cspin = 0;
  switch (channel)
  {
    case 1:
      cspin = ch1sync;
      break;
    case 2:
      cspin = ch2sync;
      break;
    case 3:
      cspin = ch3sync;
      break;
    case 4:
      cspin = ch4sync;
      break;
    case 5:
      cspin = ch5sync;
      break;
    case 6:
      cspin = ch6sync;
      break;
    case 7:
      cspin = ch7sync;
      break;
    case 8:
      cspin = ch8sync;
      break;
    case 9:
      cspin = ch9sync;
      break;
    case 10:
      cspin = ch10sync;
      break;
    case 11:
      cspin = ch11sync;
      break;
    case 12:
      cspin = ch12sync;
      break;
    case 13:
      cspin = ch13sync;
      break;
    case 14:
      cspin = ch14sync;
      break;
    case 15:
      cspin = ch15sync;
      break;
    case 16:
      cspin = ch16sync;
      break;
    case 17:
      cspin = ch17sync;
      break;
    case 18:
      cspin = ch18sync;
      break;
    case 19:
      cspin = ch19sync;
      break;
    case 20:
      cspin = ch20sync;
      break;
    case 21:
      cspin = ch21sync;
      break;
    case 22:
      cspin = ch22sync;
      break;
    case 23:
      cspin = ch23sync;
      break;
    case 24:
      cspin = ch24sync;
      break;
    }
  spiWord = AD5791_WRITE | AD5791_ADDR_REG(registerAddress) | (registerValue & 0xFFFFF); // write is bitshifted over by 23, address is bitshifter by 20
//  Serial.println("SetspiA");
//  Serial.println(spiWord,BIN);
//  Serial.println();
  
  writeCommand[0] = (spiWord >> 16) & 0x0000FF;
  writeCommand[1] = (spiWord >> 8 ) & 0x0000FF;
  writeCommand[2] = (spiWord >> 0 ) & 0x0000FF;

//  Serial.println("SetB");
//  Serial.println(writeCommand[0],BIN);
//  Serial.println(writeCommand[1],BIN);
//  Serial.println(writeCommand[2],BIN);
//  Serial.println();
  
  digitalWrite(cspin,LOW); //Here we manually set the CSpin to address the correct dac.
  status = SPI.transfer(writeCommand[0]);
  status = SPI.transfer(writeCommand[1]);
  status = SPI.transfer(writeCommand[2]);
  digitalWrite(cspin,HIGH); //Here we manually release the CS pin to stop addressing the dac.


  // spiWord = ...
  writeCommand[0] = (spiWord >> 16) & 0x0000FF;
  writeCommand[1] = (spiWord >> 8 ) & 0x0000FF;
  writeCommand[2] = (spiWord >> 0 ) & 0x0000FF;

//  Serial.println("SetC");
//  Serial.println(writeCommand[0],BIN);
//  Serial.println(writeCommand[1],BIN);
//  Serial.println(writeCommand[2],BIN);
//  Serial.println();
 
  return 0;
}

long AD5791_GetRegisterValue(int channel, unsigned char registerAddress) {
  if (channel < 1 || channel > 24) return 0;  // invalid channel: no chip select to drive
  unsigned char registerWord[3] = {0, 0, 0};
  unsigned long dataRead = 0x0;
  char status = 0;
  registerWord[0] = (AD5791_READ | AD5791_ADDR_REG(registerAddress)) >> 16;

//  Serial.println("GetA");
//  Serial.println(registerWord[0],BIN);
//  Serial.println(registerWord[1],BIN);
//  Serial.println(registerWord[2],BIN);
//  Serial.println();
  int cspin=0;
   switch (channel) // should add a function getChanPinFromChan
  {
    case 1:
      cspin = ch1sync;
      break;
    case 2:
      cspin = ch2sync;
      break;
    case 3:
      cspin = ch3sync;
      break;
    case 4:
      cspin = ch4sync;
      break;
    case 5:
      cspin = ch5sync;
      break;
    case 6:
      cspin = ch6sync;
      break;
    case 7:
      cspin = ch7sync;
      break;
    case 8:
      cspin = ch8sync;
      break;
    case 9:
      cspin = ch9sync;
      break;
    case 10:
      cspin = ch10sync;
      break;
    case 11:
      cspin = ch11sync;
      break;
    case 12:
      cspin = ch12sync;
      break;
    case 13:
      cspin = ch13sync;
      break;
    case 14:
      cspin = ch14sync;
      break;
    case 15:
      cspin = ch15sync;
      break;
    case 16:
      cspin = ch16sync;
      break;
    case 17:
      cspin = ch17sync;
      break;
    case 18:
      cspin = ch18sync;
      break;
    case 19:
      cspin = ch19sync;
      break;
    case 20:
      cspin = ch20sync;
      break;
    case 21:
      cspin = ch21sync;
      break;
    case 22:
      cspin = ch22sync;
      break;
    case 23:
      cspin = ch23sync;
      break;
    case 24:
      cspin = ch24sync;
      break;
    }

  digitalWrite(cspin,LOW);
  status = SPI.transfer(registerWord[0]);
  status = SPI.transfer(registerWord[1]);
  status = SPI.transfer(registerWord[2]);
  digitalWrite(cspin,HIGH);

//  Serial.println("GetB");
//  Serial.println(registerWord[0],BIN);
//  Serial.println(registerWord[1],BIN);
//  Serial.println(registerWord[2],BIN);
//  Serial.println();
 
     
  registerWord[0] = 0x00;
  registerWord[1] = 0x00;
  registerWord[2] = 0x00;

//  Serial.println("GetC");
//  Serial.println(registerWord[0],BIN);
//  Serial.println(registerWord[1],BIN);
//  Serial.println(registerWord[2],BIN);
//  Serial.println();

  
  digitalWrite(cspin,LOW);
  registerWord[0] = SPI.transfer(0x00);
  registerWord[1] = SPI.transfer(0x00);
  registerWord[2] = SPI.transfer(0x00);
  digitalWrite(cspin,HIGH);

//  Serial.println("GetD");
//  Serial.println(registerWord[0],BIN);
//  Serial.println(registerWord[1],BIN);
//  Serial.println(registerWord[2],BIN);
//  Serial.println();
  
  dataRead = ((long)registerWord[0] << 16) |
             ((long)registerWord[1] << 8) |
             ((long)registerWord[2] << 0);
  dataRead = dataRead&0x0FFFFF;
  return dataRead;
}

long AD5791_SetAllRegisterValue(unsigned char registerAddress, unsigned long registerValue) {
  unsigned char writeCommand[3] = {0, 0, 0};
  unsigned long spiWord = 0;
  char status = 0;
  int cspin = 0;
  
  spiWord = AD5791_WRITE | AD5791_ADDR_REG(registerAddress) | (registerValue & 0xFFFFF); // write is bitshifted over by 23, address is bitshifter by 20

  writeCommand[0] = (spiWord >> 16) & 0x0000FF;
  writeCommand[1] = (spiWord >> 8 ) & 0x0000FF;
  writeCommand[2] = (spiWord >> 0 ) & 0x0000FF;
  
  
  digitalWrite(ch1sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch2sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch3sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch4sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch5sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch6sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch7sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch8sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch9sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch10sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch11sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch12sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch13sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch14sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch15sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch16sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch17sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch18sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch19sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch20sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch21sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch22sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch23sync,LOW); //Here we manually set the CSpins
  digitalWrite(ch24sync,LOW); //Here we manually set the CSpins
  
  
  status = SPI.transfer(writeCommand[0]);
  status = SPI.transfer(writeCommand[1]);
  status = SPI.transfer(writeCommand[2]);
  
  digitalWrite(ch1sync,HIGH);
  digitalWrite(ch2sync,HIGH);
  digitalWrite(ch3sync,HIGH);
  digitalWrite(ch4sync,HIGH);
  digitalWrite(ch5sync,HIGH);
  digitalWrite(ch6sync,HIGH);
  digitalWrite(ch7sync,HIGH);
  digitalWrite(ch8sync,HIGH);
  digitalWrite(ch9sync,HIGH);
  digitalWrite(ch10sync,HIGH);
  digitalWrite(ch11sync,HIGH);
  digitalWrite(ch12sync,HIGH);
  digitalWrite(ch13sync,HIGH);
  digitalWrite(ch14sync,HIGH);
  digitalWrite(ch15sync,HIGH);
  digitalWrite(ch16sync,HIGH);
  digitalWrite(ch17sync,HIGH);
  digitalWrite(ch18sync,HIGH);
  digitalWrite(ch19sync,HIGH);
  digitalWrite(ch20sync,HIGH);
  digitalWrite(ch21sync,HIGH);
  digitalWrite(ch22sync,HIGH);
  digitalWrite(ch23sync,HIGH);
  digitalWrite(ch24sync,HIGH);
  
  return 0;
}

int initDACS() // initializes dac by setting control register and defining a voltage (currently 0 V, may eventually want to reverse command to set voltage first or init to ground)
{
   int channel = 1;
   for(int channel=1;channel<=24;channel++)
      { // loop over the available channels and set the configure the control register
      long oldCtrl1 = (AD5791_CTRL_LINCOMP(12) | AD5791_CTRL_SDODIS | AD5791_CTRL_BIN2SC | AD5791_CTRL_RBUF | AD5791_OUT_CLAMPED_6K); // construct command to send
 
      long oldCtrl2 = (AD5791_CTRL_LINCOMP(12) | AD5791_CTRL_SDODIS | AD5791_CTRL_BIN2SC | AD5791_CTRL_RBUF | AD5791_OUT_NORMAL); // construct command to send
 
      
      //Serial.println("initializing");
      //Serial.print(channel);
      double voltage = 0; // choose a voltage to init to, this could also be a trig function, etc.
      long int value = DAC_MAX_CODE*(voltage+10)/20; // convert voltage to "DAC code" (see page 21 of datasheet)
      value = value << (20-MAX_RESOLUTION); // bitshift depending on whether we are using the 18 or 20 bit dacs.
      // set control register with output clamped
      long status = AD5791_SetRegisterValue(channel, AD5791_REG_CTRL, oldCtrl1); // here we set the status register of the dac. In the end we probably just want to do this the first time we loop.
      //set voltage to roughly 0 V
      status = AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value); // here is where we set and update value of DAC.
      ldacPulse(); // latch the staged value to the output
      // unclamp output
      status = AD5791_SetRegisterValue(channel, AD5791_REG_CTRL, oldCtrl2); // here we set the status register of the dac. In the end we probably just want to do this the first time we loop.
      
      }
      
    return 0;
}

int prailDACS() // initializes dac by setting control register and defining a voltage (currently 0 V, may eventually want to reverse command to set voltage first or init to ground)
{
   int channel = 1;
   for(int channel=1;channel<=24;channel++)
      { // loop over the available channels and set the configure the control register
     
      long oldCtrl = (AD5791_CTRL_LINCOMP(12) | AD5791_CTRL_SDODIS | AD5791_CTRL_BIN2SC | AD5791_CTRL_RBUF | AD5791_OUT_NORMAL); // construct command to send
 
      long status = AD5791_SetRegisterValue(channel, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to do this the first time we loop.
      //Serial.println("initializing");
      //Serial.print(channel);
      double voltage = 0; // choose a voltage to init to, this could also be a trig function, etc.
      long int value = DAC_MAX_CODE; // convert voltage to "DAC code" (see page 21 of datasheet)
      value = value << (20-MAX_RESOLUTION); // bitshift depending on whether we are using the 18 or 20 bit dacs.
      status = AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value); // here is where we set and update value of DAC.
      ldacPulse(); // latch the staged value to the output
      }
      
    return 0;
}

int nrailDACS() // initializes dac by setting control register and defining a voltage (currently 0 V, may eventually want to reverse command to set voltage first or init to ground)
{
   int channel = 1;
   for(int channel=1;channel<=24;channel++)
      { // loop over the available channels and set the configure the control register
     
      long oldCtrl = (AD5791_CTRL_LINCOMP(12) | AD5791_CTRL_SDODIS | AD5791_CTRL_BIN2SC | AD5791_CTRL_RBUF | AD5791_OUT_NORMAL); // construct command to send
 
      long status = AD5791_SetRegisterValue(channel, AD5791_REG_CTRL, oldCtrl); // here we set the status register of the dac. In the end we probably just want to do this the first time we loop.
      //Serial.println("initializing");
      //Serial.print(channel);
      double voltage = 0; // choose a voltage to init to, this could also be a trig function, etc.
      long int value = 0; // convert voltage to "DAC code" (see page 21 of datasheet)
      value = value << (20-MAX_RESOLUTION); // bitshift depending on whether we are using the 18 or 20 bit dacs.
      status = AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value); // here is where we set and update value of DAC.
      ldacPulse(); // latch the staged value to the output
      }
      
    return 0;
}


// loadDACvoltage(): clamps, updates chXvoltage tracking and writes the DAC code to
// the chip's input register. It does NOT pulse LDAC, so the output does not move
// until the caller calls ldacPulse(). Use it to stage several channels and then
// update them all at the same instant. setDACvoltage() (below) = load + latch.
int loadDACvoltage(int channel, double voltage)
{
  if (channel < 1 || channel > 24) return -1;  // invalid channel
  if (voltage != voltage) return -1;           // NaN: never write it (it would become DAC code 0 = negative rail)
  syncPulseSpecDirty = true;                   // a tracked voltage is about to change: SYNCPULSESPEC must recompute its levels
  // add conditional here to check voltage value is in range.
  if(voltage > 9.99)
  {
   voltage = 9.99;
  }
  if(voltage < -9.99)
  {
    voltage = -9.99;
  }
long int value = floor(DAC_MAX_CODE/2);

  // setDACvoltage ALWAYS updates chXvoltage tracking. Pulse spec execute
  // functions use writeVoltageToHardware() instead, which bypasses tracking.
  // This means SETVOLT always shifts the pulse center on the next cycle.

  switch (channel) {
    case 1:
      ch1voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch1negativemax)/(ch1positivemax-ch1negativemax));
      break;
    case 2:
      ch2voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch2negativemax)/(ch2positivemax-ch2negativemax));
      break;
    case 3:
      ch3voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch3negativemax)/(ch3positivemax-ch3negativemax));
      break;
    case 4:
      ch4voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch4negativemax)/(ch4positivemax-ch4negativemax));
      break;
    case 5:
      ch5voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch5negativemax)/(ch5positivemax-ch5negativemax));
      break;
    case 6:
      ch6voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch6negativemax)/(ch6positivemax-ch6negativemax));
      break;
    case 7:
      ch7voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch7negativemax)/(ch7positivemax-ch7negativemax));
      break;
    case 8:
      ch8voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch8negativemax)/(ch8positivemax-ch8negativemax));
      break;
    case 9:
      ch9voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch9negativemax)/(ch9positivemax-ch9negativemax));
      break;
    case 10:
      ch10voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch10negativemax)/(ch10positivemax-ch10negativemax));
      break;
    case 11:
      ch11voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch11negativemax)/(ch11positivemax-ch11negativemax));
      break;
    case 12:
      ch12voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch12negativemax)/(ch12positivemax-ch12negativemax));
      break;
    case 13:
      ch13voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch13negativemax)/(ch13positivemax-ch13negativemax));
      break;
    case 14:
      ch14voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch14negativemax)/(ch14positivemax-ch14negativemax));
      break;
    case 15:
      ch15voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch15negativemax)/(ch15positivemax-ch15negativemax));
      break;
    case 16:
      ch16voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch16negativemax)/(ch16positivemax-ch16negativemax));
      break;
    case 17:
      ch17voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch17negativemax)/(ch17positivemax-ch17negativemax));
      break;
    case 18:
      ch18voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch18negativemax)/(ch18positivemax-ch18negativemax));
      break;
    case 19:
      ch19voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch19negativemax)/(ch19positivemax-ch19negativemax));
      break;
    case 20:
      ch20voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch20negativemax)/(ch20positivemax-ch20negativemax));
      break;
    case 21:
      ch21voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch21negativemax)/(ch21positivemax-ch21negativemax));
      break;
    case 22:
      ch22voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch22negativemax)/(ch22positivemax-ch22negativemax));
      break;
    case 23:
      ch23voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch23negativemax)/(ch23positivemax-ch23negativemax));
      break;
    case 24:
      ch24voltage = voltage;
      value = floor(DAC_MAX_CODE*(voltage - ch24negativemax)/(ch24positivemax-ch24negativemax));
      break;
  }

    
  //long int value = floor(DAC_MAX_CODE*(voltage+10)/20); // convert voltage to "DAC code" (see page 21 of datasheet)
  //Serial.println();
  //Serial.println(value,BIN);
  value = value << (20-MAX_RESOLUTION); // bitshift depending on whether we are using the 18 or 20 bit dacs.
  //Serial.println();
  //Serial.println(value,BIN);
  long status = AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value); // here is where we set and update value of DAC.
  return 0;
}

// setDACvoltage(): set one channel and update its output immediately.
// Same interface and same result as before; it now latches with an LDAC pulse
// instead of relying on LDAC being held LOW (transparent).
int setDACvoltage(int channel, double voltage)
{
  int status = loadDACvoltage(channel, voltage);
  if (status == 0) ldacPulse();
  return status;
}

int setDACcode(int channel, long int code) // initializes dac by setting control register and defining a voltage (currently 0 V, may eventually want to reverse command to set voltage first or init to ground)
{
  if (channel < 1 || channel > 24) return -1;  // invalid channel
  // add conditional here to check voltage value is in range.
  if(code > DAC_MAX_CODE)
  {
   code = DAC_MAX_CODE;
   //Serial.println("Holy shit that was close... you just tried to make the DAC adjust it's output by 20V... that wasn't very smart");
  }

  if(code < 0)
  {
   code = 0;
   SerialUSB.println("what are you doing? don't set negative dac codes.");
  }
  
  long int value = code;
  //Serial.println();
  //Serial.println(value,BIN);
  value = value << (20-MAX_RESOLUTION); // bitshift depending on whether we are using the 18 or 20 bit dacs.
  //Serial.println();
  //Serial.println(value,BIN);
  long status = AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value); // here is where we set and update value of DAC.
  ldacPulse(); // latch the staged value to the output
  return 0;
}

// Set the tracked voltage of a channel without writing to the DAC (same clamp as
// loadDACvoltage). Used when a preloaded first update has been latched by the trigger.
void trackDACvoltage(int channel, double voltage) {
  if (channel < 1 || channel > 24) return;
  if (voltage != voltage) return;
  syncPulseSpecDirty = true;
  if (voltage > 9.99) voltage = 9.99;
  if (voltage < -9.99) voltage = -9.99;
  switch (channel) {
    case 1: ch1voltage = voltage; break;
    case 2: ch2voltage = voltage; break;
    case 3: ch3voltage = voltage; break;
    case 4: ch4voltage = voltage; break;
    case 5: ch5voltage = voltage; break;
    case 6: ch6voltage = voltage; break;
    case 7: ch7voltage = voltage; break;
    case 8: ch8voltage = voltage; break;
    case 9: ch9voltage = voltage; break;
    case 10: ch10voltage = voltage; break;
    case 11: ch11voltage = voltage; break;
    case 12: ch12voltage = voltage; break;
    case 13: ch13voltage = voltage; break;
    case 14: ch14voltage = voltage; break;
    case 15: ch15voltage = voltage; break;
    case 16: ch16voltage = voltage; break;
    case 17: ch17voltage = voltage; break;
    case 18: ch18voltage = voltage; break;
    case 19: ch19voltage = voltage; break;
    case 20: ch20voltage = voltage; break;
    case 21: ch21voltage = voltage; break;
    case 22: ch22voltage = voltage; break;
    case 23: ch23voltage = voltage; break;
    case 24: ch24voltage = voltage; break;
  }
}

double getDACvoltage(int channel)
{
  double value = 0.0;  // returned for invalid channels
  switch (channel) {
    case 1:
      value = ch1voltage;
      break;
    case 2:
      value = ch2voltage;
      break;
    case 3:
       value = ch3voltage;
      break;
    case 4:
       value = ch4voltage;
      break;
    case 5:
       value = ch5voltage;
      break;
    case 6:
       value = ch6voltage;
      break;
    case 7:
       value = ch7voltage;
      break;
    case 8:
       value = ch8voltage;
      break;
    case 9:
       value = ch9voltage;
      break;
    case 10:
      value = ch10voltage;
      break;
    case 11:
       value = ch11voltage;
      break;
    case 12:
       value = ch12voltage;
      break;
    case 13:
       value = ch13voltage;
      break;
    case 14:
       value = ch14voltage;
      break;
    case 15:
      value = ch15voltage;
      break;
    case 16:
      value = ch16voltage;
      break;
    case 17:
       value = ch17voltage;
      break;
    case 18:
       value = ch18voltage;
      break;
    case 19:
      value = ch19voltage;
      break;
    case 20:
     value = ch20voltage;
      break;
    case 21:
      value = ch21voltage;
      break;
    case 22:
     value = ch22voltage;
      break;
    case 23:
       value = ch23voltage;
      break;
    case 24:
       value = ch24voltage;
      break;
  }
  
  return value;
}

void triggerISR(){

  // --- For triggered modes, just set a flag and return.
  // The actual execution happens in loop() so serial commands remain responsive.
  // executingWaveform prevents re-triggering during playback.
  if (executingWaveform) return;  // ignore triggers during playback
  if (triggerSweepEnabled || triggerPTEnabled || trigger2DSweepEnabled ||
      triggeredPTMultiChanEnabled || triggerVirtualSweepEnabled || triggerVirtual2DSweepEnabled ||
      triggerSweepMChanEnabled || trigger2DSweepMChanEnabled) {
    if (preloadArmed) {
      // The first update of the enabled mode is already in the DAC input registers:
      // latch it now. The main loop is idle whenever preloadArmed is set, so this LDAC
      // pulse cannot collide with an SPI write.
      if (preloadPulse) ldacPulse();
      uint8_t mm = preloadMarkerMask;
      if (mm) {
        if (mm & 1) digitalWrite(marker1pin, preloadMarker[0]);
        if (mm & 2) digitalWrite(marker2pin, preloadMarker[1]);
        if (mm & 4) digitalWrite(marker3pin, preloadMarker[2]);
        if (mm & 8) digitalWrite(marker4pin, preloadMarker[3]);
      }
      preloadArmed = false;
      preloadFired = true;
      executingWaveform = true;   // no re-trigger from here on; the main loop plays the rest
    }
    triggerFired = true;
    return;
  }
  
  // --- ORIGINAL: Legacy RAMP behavior (runs in ISR context) ---
  if (triggerISRramp.armed) {

    // fire the preloaded first step
    // digitalWrite(ldac1, LOW);
    // digitalWrite(ldac2, LOW);
    // digitalWrite(ldac3, LOW);
    
    for (int i = 0; i < triggerISRramp.numPoints; i++) {

      // if (i == 0) {
      //   delayMicroseconds(triggerISRramp.dwellingTime - 50); // unit is microsecond
      // } else {
      //   setDACvoltage(triggerISRramp.channel, triggerISRramp.vStart + i * triggerISRramp.vStep);
      //   delayMicroseconds(triggerISRramp.dwellingTime - 50); // unit is microsecond
      // }
      setDACvoltage(triggerISRramp.channel, triggerISRramp.vStart + i * triggerISRramp.vStep);
      if (triggerISRramp.dwellingTime > LEGACY_RAMP_DWELL_OFFSET) {
        delayMicroseconds(triggerISRramp.dwellingTime - LEGACY_RAMP_DWELL_OFFSET);
      }
      
    } 

    // preload the first step for next trigger
    // digitalWrite(ldac1, HIGH);
    // digitalWrite(ldac2, HIGH);
    // digitalWrite(ldac3, HIGH);
    // setDACvoltage(triggerISRramp.channel, triggerISRramp.vStart);
    
  }
}

// ============================================================================
// --- Helper: safe dwell ---
// Applies the programmable dwellOffset. If the requested dwell minus offset
// would be negative, no delay is applied.
// ============================================================================
void safeDwell(unsigned long requestedDwell) {
  if (requestedDwell > dwellOffset) {
    delayMicroseconds(requestedDwell - dwellOffset);
  }
  // else: dwell is less than or equal to offset, no additional delay
}

// ============================================================================
// --- NEW: executePulseTable() ---
// Called from loop() when triggerPTEnabled and triggerFired.
// Plays through the pulse table: for each step, sets the voltage on the
// specified channel and then dwells for the specified time.
// No preloading - just straightforward set-and-dwell.
// ============================================================================
void executePulseTable() {
  // Save the starting voltage of every DAC channel referenced in the table,
  // so each trigger starts from (and returns to) the same state.
  double savedV[25];
  bool used[25] = {false};
  for (int i = 0; i < ptLength; i++) {
    int ch = pulseTable[i].channel;
    if (ch >= 1 && ch <= 24 && !used[ch]) {
      used[ch] = true;
      savedV[ch] = getDACvoltage(ch);
    }
  }
  // Entry 0 may already be on the output (latched by the trigger interrupt). The saved
  // voltages above were read first, so the table still returns to where it started.
  bool firstDone = preloadConsume();
  if (firstDone) preloadApplyTracking();

  for (int i = 0; i < ptLength; i++) {
    int ch = pulseTable[i].channel;
    if (ch < 1 || ch > 28) continue;  // skip invalid / unset entries
    if (i == 0 && firstDone) {
      // already done by the trigger interrupt
    } else if (ch >= 25 && ch <= 28) {
      // Marker channel: write digital state (voltage != 0 means HIGH)
      int pin;
      switch (ch) {
        case 25: pin = marker1pin; break;
        case 26: pin = marker2pin; break;
        case 27: pin = marker3pin; break;
        case 28: pin = marker4pin; break;
      }
      digitalWrite(pin, (pulseTable[i].voltage != 0) ? HIGH : LOW);
    } else {
      setDACvoltage(ch, pulseTable[i].voltage);
    }
    if (pulseTable[i].dwellTime > 0) {
      safeDwell(pulseTable[i].dwellTime);
    }
  }

  // Restore DAC channels to their starting voltages. Markers persist.
  for (int ch = 1; ch <= 24; ch++) {
    if (used[ch]) setDACvoltage(ch, savedV[ch]);
  }
}

// ============================================================================
// --- NEW: executeSweep() ---
// Called from loop() when triggerSweepEnabled and triggerFired.
// Plays a linear sweep on sweepConfig.channel from startVoltage to stopVoltage
// broken into numPoints steps, with optional dwell per point.
// No preloading - just straightforward set-and-dwell.
// ============================================================================
void executeSweep() {
  if (!sweepConfig.configured || sweepConfig.numPoints < 2) { preloadConsume(); return; }
  
  double vStep = (sweepConfig.stopVoltage - sweepConfig.startVoltage) / (sweepConfig.numPoints - 1);
  bool firstDone = preloadConsume();          // point 0 already latched by the trigger interrupt?
  if (firstDone) preloadApplyTracking();
  
  for (int i = 0; i < sweepConfig.numPoints; i++) {
    double voltage = sweepConfig.startVoltage + i * vStep;
    if (!(i == 0 && firstDone)) setDACvoltage(sweepConfig.channel, voltage);
    if (sweepConfig.dwellPerPoint > 0) {
      safeDwell(sweepConfig.dwellPerPoint);
    }
  }

  // Return the channel to the start voltage
  setDACvoltage(sweepConfig.channel, sweepConfig.startVoltage);
}

// ============================================================================
// --- NEW: execute2DSweep() ---
// Called from loop() when trigger2DSweepEnabled and triggerFired.
// Outer loop steps through the outer channel voltages. For each outer step,
// the inner channel is swept from start to stop. After the inner sweep
// completes, the inner channel resets and the outer channel increments.
// ============================================================================
void execute2DSweep() {
  if (!sweep2DConfig.configured) { preloadConsume(); return; }
  if (sweep2DConfig.innerPoints < 2 || sweep2DConfig.outerPoints < 2) { preloadConsume(); return; }
  bool firstDone = preloadConsume();          // first outer point already latched by the trigger interrupt?
  if (firstDone) preloadApplyTracking();
  
  double innerStep = (sweep2DConfig.innerStopV - sweep2DConfig.innerStartV) / (sweep2DConfig.innerPoints - 1);
  double outerStep = (sweep2DConfig.outerStopV - sweep2DConfig.outerStartV) / (sweep2DConfig.outerPoints - 1);
  
  for (int o = 0; o < sweep2DConfig.outerPoints; o++) {
    // Set outer channel voltage
    double outerVoltage = sweep2DConfig.outerStartV + o * outerStep;
    if (!(o == 0 && firstDone)) setDACvoltage(sweep2DConfig.outerChannel, outerVoltage);
    if (sweep2DConfig.outerDwell > 0) {
      safeDwell(sweep2DConfig.outerDwell);
    }
    
    // Sweep inner channel
    for (int i = 0; i < sweep2DConfig.innerPoints; i++) {
      double innerVoltage = sweep2DConfig.innerStartV + i * innerStep;
      setDACvoltage(sweep2DConfig.innerChannel, innerVoltage);
      if (sweep2DConfig.innerDwell > 0) {
        safeDwell(sweep2DConfig.innerDwell);
      }
    }
    
    // Reset inner channel to start voltage before next outer step
    setDACvoltage(sweep2DConfig.innerChannel, sweep2DConfig.innerStartV);
  }

  // Return both channels to their start voltages
  setDACvoltage(sweep2DConfig.outerChannel, sweep2DConfig.outerStartV);
  setDACvoltage(sweep2DConfig.innerChannel, sweep2DConfig.innerStartV);
}

// ============================================================================
// --- writeVoltageToHardware() ---
// Writes a voltage to a DAC channel WITHOUT updating the chXvoltage tracking
// variable. Used by pulse spec functions so the stored base voltage (set by
// SETVOLT) is never corrupted by the pulse toggling.
// ============================================================================
void writeVoltageToHardware(int channel, double voltage) {
  if (voltage != voltage) return;              // NaN: never write it (it would become DAC code 0 = negative rail)
  if (channel < 1 || channel > 24) return;  // invalid channel
  if (voltage > 9.99) voltage = 9.99;
  if (voltage < -9.99) voltage = -9.99;
  double posmax, negmax;
  switch (channel) {
    case 1: posmax=ch1positivemax; negmax=ch1negativemax; break;
    case 2: posmax=ch2positivemax; negmax=ch2negativemax; break;
    case 3: posmax=ch3positivemax; negmax=ch3negativemax; break;
    case 4: posmax=ch4positivemax; negmax=ch4negativemax; break;
    case 5: posmax=ch5positivemax; negmax=ch5negativemax; break;
    case 6: posmax=ch6positivemax; negmax=ch6negativemax; break;
    case 7: posmax=ch7positivemax; negmax=ch7negativemax; break;
    case 8: posmax=ch8positivemax; negmax=ch8negativemax; break;
    case 9: posmax=ch9positivemax; negmax=ch9negativemax; break;
    case 10: posmax=ch10positivemax; negmax=ch10negativemax; break;
    case 11: posmax=ch11positivemax; negmax=ch11negativemax; break;
    case 12: posmax=ch12positivemax; negmax=ch12negativemax; break;
    case 13: posmax=ch13positivemax; negmax=ch13negativemax; break;
    case 14: posmax=ch14positivemax; negmax=ch14negativemax; break;
    case 15: posmax=ch15positivemax; negmax=ch15negativemax; break;
    case 16: posmax=ch16positivemax; negmax=ch16negativemax; break;
    case 17: posmax=ch17positivemax; negmax=ch17negativemax; break;
    case 18: posmax=ch18positivemax; negmax=ch18negativemax; break;
    case 19: posmax=ch19positivemax; negmax=ch19negativemax; break;
    case 20: posmax=ch20positivemax; negmax=ch20negativemax; break;
    case 21: posmax=ch21positivemax; negmax=ch21negativemax; break;
    case 22: posmax=ch22positivemax; negmax=ch22negativemax; break;
    case 23: posmax=ch23positivemax; negmax=ch23negativemax; break;
    case 24: posmax=ch24positivemax; negmax=ch24negativemax; break;
    default: posmax=10.0; negmax=-10.0; break;
  }
  long int value = floor(DAC_MAX_CODE * (voltage - negmax) / (posmax - negmax));
  value = value << (20 - MAX_RESOLUTION);
  AD5791_SetRegisterValue(channel, AD5791_REG_DAC, value);
  ldacPulse(); // latch the staged value to the output
}

// ============================================================================
// --- executePulseSpec() ---
// Called from loop() every iteration when pulseSpecEnabled is true.
// 
// DESIGN: All parameters and base voltage are read fresh from globals at the
// start of each cycle. writeVoltageToHardware() writes directly to the DAC
// without touching chXvoltage tracking. This means:
//   - SETVOLT on the pulsed channel changes chXvoltage, shifting the center
//     of the square wave on the very next cycle
//   - PULSESPECPARAMS can be called at any time (even while running) and
//     changes to delta1, delta2, duty, dwell, channel take effect next cycle
//   - The chXvoltage tracking is NEVER corrupted by the pulse toggling
// ============================================================================
void executePulseSpec() {
  int ch = pulseSpecConfig.channel;
  double baseV = getDACvoltage(ch);
  double lowV  = baseV - pulseSpecConfig.delta1;
  double highV = baseV + pulseSpecConfig.delta2;
  unsigned long lowTime  = (unsigned long)(pulseSpecConfig.dwell * (1.0 - pulseSpecConfig.duty));
  unsigned long highTime = (unsigned long)(pulseSpecConfig.dwell * pulseSpecConfig.duty);
  
  // LOW phase: write directly to hardware (does NOT touch chXvoltage)
  writeVoltageToHardware(ch, lowV);
  if (lowTime > 0) {
    safeDwell(lowTime);
  }
  
  // HIGH phase: write directly to hardware (does NOT touch chXvoltage)
  writeVoltageToHardware(ch, highV);
  if (highTime > 0) {
    safeDwell(highTime);
  }
}

// ============================================================================
// --- NEW: safeDwellAllCh() ---
// Like safeDwell but uses allChannelDwellOffset for SYNCPULSESPEC timing.
// ============================================================================
void safeDwellAllCh(unsigned long requestedDwell) {
  if (requestedDwell > allChannelDwellOffset) {
    delayMicroseconds(requestedDwell - allChannelDwellOffset);
  }
}

// ============================================================================
// --- NEW: loadAllChannelsWithDeltas() ---
// Loads all 24 DAC channels via SPI with LDAC HIGH (its idle state: values staged
// but not output). For each channel, the voltage loaded is (base + delta), where base
// comes from getDACvoltage() and delta comes from the syncPulseSpecDeltas array.
// sign: +1 for HIGH phase (add delta2), -1 for LOW phase (subtract delta1).
// After loading, caller must call ldacPulse() to update all outputs simultaneously.
// ============================================================================
// loadChannelsWithDeltas(): same, but only for the channels whose bit (ch-1) is set
// in channelMask. Returns the number of channels loaded.
void loadAllChannelsWithDeltas(int phase) {
  loadChannelsWithDeltas(phase, 0xFFFFFFUL);
}

int loadChannelsWithDeltas(int phase, unsigned long channelMask) {
  // phase 0 = LOW (subtract delta1), phase 1 = HIGH (add delta2)
  int numLoaded = 0;
  for (int ch = 1; ch <= 24; ch++) {
    if (!(channelMask & (1UL << (ch - 1)))) continue;
    numLoaded++;
    double baseV = getDACvoltage(ch);
    double delta;
    if (phase == 0) {
      delta = -syncPulseSpecDeltas[ch - 1].delta1;
    } else {
      delta = syncPulseSpecDeltas[ch - 1].delta2;
    }
    double voltage = baseV + delta;

    // Clamp voltage
    if (voltage > 9.99) voltage = 9.99;
    if (voltage < -9.99) voltage = -9.99;

    // Compute DAC code using same per-channel calibration as setDACvoltage
    double posmax, negmax;
    switch (ch) {
      case 1: posmax = ch1positivemax; negmax = ch1negativemax; break;
      case 2: posmax = ch2positivemax; negmax = ch2negativemax; break;
      case 3: posmax = ch3positivemax; negmax = ch3negativemax; break;
      case 4: posmax = ch4positivemax; negmax = ch4negativemax; break;
      case 5: posmax = ch5positivemax; negmax = ch5negativemax; break;
      case 6: posmax = ch6positivemax; negmax = ch6negativemax; break;
      case 7: posmax = ch7positivemax; negmax = ch7negativemax; break;
      case 8: posmax = ch8positivemax; negmax = ch8negativemax; break;
      case 9: posmax = ch9positivemax; negmax = ch9negativemax; break;
      case 10: posmax = ch10positivemax; negmax = ch10negativemax; break;
      case 11: posmax = ch11positivemax; negmax = ch11negativemax; break;
      case 12: posmax = ch12positivemax; negmax = ch12negativemax; break;
      case 13: posmax = ch13positivemax; negmax = ch13negativemax; break;
      case 14: posmax = ch14positivemax; negmax = ch14negativemax; break;
      case 15: posmax = ch15positivemax; negmax = ch15negativemax; break;
      case 16: posmax = ch16positivemax; negmax = ch16negativemax; break;
      case 17: posmax = ch17positivemax; negmax = ch17negativemax; break;
      case 18: posmax = ch18positivemax; negmax = ch18negativemax; break;
      case 19: posmax = ch19positivemax; negmax = ch19negativemax; break;
      case 20: posmax = ch20positivemax; negmax = ch20negativemax; break;
      case 21: posmax = ch21positivemax; negmax = ch21negativemax; break;
      case 22: posmax = ch22positivemax; negmax = ch22negativemax; break;
      case 23: posmax = ch23positivemax; negmax = ch23negativemax; break;
      case 24: posmax = ch24positivemax; negmax = ch24negativemax; break;
      default: posmax = 10.0; negmax = -10.0; break;
    }
    long int value = floor(DAC_MAX_CODE * (voltage - negmax) / (posmax - negmax));
    value = value << (20 - MAX_RESOLUTION);
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, value);
  }
  return numLoaded;
}

// ============================================================================
// --- NEW: executeSyncPulseSpec() ---
// Called from loop() every iteration when syncPulseSpecEnabled is true.
// Uses LDAC to synchronize the pulsed channels (LDAC idles HIGH, loads are staged):
//   1. Load every channel that has a nonzero delta with its LOW-phase voltage (base - delta1)
//   2. Pulse LDAC LOW (all loaded channels update simultaneously)
//   3. Dwell for LOW phase
//   4. Load the same channels with their HIGH-phase voltage (base + delta2)
//   5. Pulse LDAC LOW (all loaded channels update simultaneously)
//   6. Dwell for HIGH phase
// Channels with delta1=0 and delta2=0 are not loaded at all.
// Dwell compensation = allChannelDwellOffset * (channels loaded)/24.
// ============================================================================
// --- executeSyncPulseSpec() ---
// Called from loop() every iteration when syncPulseSpecEnabled is true.
// Uses LDAC to synchronize the pulsed channels. Per-channel deltas read fresh
// from syncPulseSpecDeltas[]. Duty/dwell read fresh from globals.
// All params (including per-channel deltas) can be changed on the fly via
// serial commands while running — changes take effect on the next cycle.
// ============================================================================
// Re-writes the four marker outputs with the levels they already have. This changes
// nothing at the pins; it is done so that an update in SYNCPULSESPEC and in the
// multi-channel sweeps does exactly the same work as a pulse-table step (which sets its
// markers on every step) and therefore has the same overhead and the same calibration.
void holdMarkers(const int * m) {
  digitalWrite(marker1pin, m[0]);
  digitalWrite(marker2pin, m[1]);
  digitalWrite(marker3pin, m[2]);
  digitalWrite(marker4pin, m[3]);
}

// Works out the LOW/HIGH DAC words of all channels, the phase times and the set of
// pulsed channels. Uses exactly the conversion loadChannelsWithDeltas() uses.
void rebuildSyncPulseSpecCache() {
  syncPulseSpecDirty = false;   // cleared first: a change arriving during the rebuild marks it dirty again
  syncPSLowTime  = (unsigned long)(syncPulseSpecDwell * (1.0 - syncPulseSpecDuty));
  syncPSHighTime = (unsigned long)(syncPulseSpecDwell * syncPulseSpecDuty);
  unsigned long mask = 0;
  for (int ch = 1; ch <= 24; ch++) {
    double d1 = syncPulseSpecDeltas[ch - 1].delta1;
    double d2 = syncPulseSpecDeltas[ch - 1].delta2;
    if (d1 != 0.0 || d2 != 0.0) mask |= (1UL << (ch - 1));
    double baseV = getDACvoltage(ch);
    syncPSLowValue[ch]  = voltageToDACcode(ch, baseV - d1) << (20 - MAX_RESOLUTION);
    syncPSHighValue[ch] = voltageToDACcode(ch, baseV + d2) << (20 - MAX_RESOLUTION);
  }
  syncPSActiveMask = mask;
  syncPSMarker[0] = digitalRead(marker1pin); syncPSMarker[1] = digitalRead(marker2pin);
  syncPSMarker[2] = digitalRead(marker3pin); syncPSMarker[3] = digitalRead(marker4pin);
}

void executeSyncPulseSpec() {
  // Levels are precomputed; they are recomputed here only after a command or a voltage change.
  if (syncPulseSpecDirty) rebuildSyncPulseSpecCache();

  // Only channels with a nonzero delta are pulsed. A channel with delta1 = delta2 = 0
  // never moves, so it is not loaded at all.
  unsigned long activeMask = syncPSActiveMask;

  // LOW phase: load the active channels with (base - delta1).
  // Channels that were active on the previous cycle but have since had their deltas
  // zeroed are included once more here; their delta is 0, so this returns them to base.
  // LDAC idles HIGH, so the loads below are only staged.
  unsigned long loadMask = activeMask | syncPulseSpecPrevMask;
  int numLoaded = 0;
  while (loadMask != 0) {
    int ch = __builtin_ctzl(loadMask) + 1;
    loadMask &= loadMask - 1;
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, syncPSLowValue[ch]);
    numLoaded++;
  }
  ldacPulse();                // all loaded channels update simultaneously
  holdMarkers(syncPSMarker);
  syncPulseSpecPrevMask = activeMask;
  if (syncPSLowTime > 0) {
    unsigned long offset = syncDwellOffsetLUT[numLoaded];
    if (syncPSLowTime > offset) delayMicroseconds(syncPSLowTime - offset);
  }

  // HIGH phase: load the active channels with (base + delta2)
  loadMask = activeMask;
  numLoaded = 0;
  while (loadMask != 0) {
    int ch = __builtin_ctzl(loadMask) + 1;
    loadMask &= loadMask - 1;
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, syncPSHighValue[ch]);
    numLoaded++;
  }
  ldacPulse();                // all loaded channels update simultaneously
  holdMarkers(syncPSMarker);
  if (syncPSHighTime > 0) {
    unsigned long offset = syncDwellOffsetLUT[numLoaded];
    if (syncPSHighTime > offset) delayMicroseconds(syncPSHighTime - offset);
  }
}

// ============================================================================
// --- NEW: Triggered Multi-Channel Pulse Table ---
// Structure mirrors the FASTDAC: mcPulseTable[row][timeindex]
//   Row 0 = dwell times in microseconds
//   Rows 1-24 = signed DAC code offsets (deltas from each channel's base voltage)
//   Rows 25-28 = marker states (0/1)
// Max 500 time steps. At each step only the channels whose value changes at that
// step are loaded; they are updated together with one LDAC pulse.
// ============================================================================
// mcPulseTable and mcPTNumSteps are defined in CommandLine.h
// setMCPTvalue and getMCPTvalue are defined in CommandLine.h

// ============================================================================
// --- NEW: executeTriggeredPTMultiChan() ---
// Called from loop() when triggeredPTMultiChanEnabled and triggerFired.
// For each time step (LDAC idles HIGH, so loads are staged):
//   1. Load each channel whose delta differs from the previous step with (base code + delta code)
//   2. Pulse LDAC LOW (all loaded channels update simultaneously)
//   3. Dwell for the time specified in row 0, less the offset for the number of channels loaded
// No preloading — all loading happens after the trigger fires.
// Dwell offset is interpolated between the 1-channel and 24-channel calibration values.
// ============================================================================
// Converts a voltage to a DAC code using the channel's own rail calibration
// (same math as setDACvoltage, without touching voltage tracking).
// Exact (unrounded, unclamped) DAC code of a voltage on a channel, using that channel's
// calibrated rails. voltageToDACcode() below is floor() of this after clamping to +/-9.99 V.
double voltageToDACcodeExact(int channel, double voltage) {
  double posmax, negmax;
  switch (channel) {
    case 1: posmax=ch1positivemax; negmax=ch1negativemax; break;
    case 2: posmax=ch2positivemax; negmax=ch2negativemax; break;
    case 3: posmax=ch3positivemax; negmax=ch3negativemax; break;
    case 4: posmax=ch4positivemax; negmax=ch4negativemax; break;
    case 5: posmax=ch5positivemax; negmax=ch5negativemax; break;
    case 6: posmax=ch6positivemax; negmax=ch6negativemax; break;
    case 7: posmax=ch7positivemax; negmax=ch7negativemax; break;
    case 8: posmax=ch8positivemax; negmax=ch8negativemax; break;
    case 9: posmax=ch9positivemax; negmax=ch9negativemax; break;
    case 10: posmax=ch10positivemax; negmax=ch10negativemax; break;
    case 11: posmax=ch11positivemax; negmax=ch11negativemax; break;
    case 12: posmax=ch12positivemax; negmax=ch12negativemax; break;
    case 13: posmax=ch13positivemax; negmax=ch13negativemax; break;
    case 14: posmax=ch14positivemax; negmax=ch14negativemax; break;
    case 15: posmax=ch15positivemax; negmax=ch15negativemax; break;
    case 16: posmax=ch16positivemax; negmax=ch16negativemax; break;
    case 17: posmax=ch17positivemax; negmax=ch17negativemax; break;
    case 18: posmax=ch18positivemax; negmax=ch18negativemax; break;
    case 19: posmax=ch19positivemax; negmax=ch19negativemax; break;
    case 20: posmax=ch20positivemax; negmax=ch20negativemax; break;
    case 21: posmax=ch21positivemax; negmax=ch21negativemax; break;
    case 22: posmax=ch22positivemax; negmax=ch22negativemax; break;
    case 23: posmax=ch23positivemax; negmax=ch23negativemax; break;
    case 24: posmax=ch24positivemax; negmax=ch24negativemax; break;
    default: posmax=10.0; negmax=-10.0; break;
  }
  return DAC_MAX_CODE * (voltage - negmax) / (posmax - negmax);
}

long int voltageToDACcode(int channel, double voltage) {
  if (voltage > 9.99) voltage = 9.99;
  if (voltage < -9.99) voltage = -9.99;
  return floor(voltageToDACcodeExact(channel, voltage));
}

// Re-latches the channels selected by channelMask (bit ch-1) at their tracked
// (SETVOLT) voltage in a single LDAC update. Does not change chXvoltage tracking.
void reloadBaseVoltages(unsigned long channelMask) {
  ldacIdle();
  for (int ch = 1; ch <= 24; ch++) {
    if (!(channelMask & (1UL << (ch - 1)))) continue;
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, voltageToDACcode(ch, getDACvoltage(ch)) << (20 - MAX_RESOLUTION));
  }
  ldacPulse();
}

void reloadAllBaseVoltages() {
  reloadBaseVoltages(0xFFFFFFUL);
}

// Dwell compensation for a synchronized update that loaded numLoaded channels.
// The offset is interpolated between the calibrated 1-channel and 24-channel
// overheads (see syncDwellOffsetLUT in CommandLine.h); here it is one array read.
// With numLoaded = 24 this is exactly safeDwellAllCh().
void safeDwellSync(unsigned long requestedDwell, int numLoaded) {
  if (numLoaded < 0) numLoaded = 0;
  if (numLoaded > 24) numLoaded = 24;
  unsigned long offset = syncDwellOffsetLUT[numLoaded];
  if (requestedDwell > offset) {
    delayMicroseconds(requestedDwell - offset);
  }
}

void executeTriggeredPTMultiChan() {
  // Base codes come from each channel's tracked voltage (set by SETVOLT); they are
  // only needed for channels that have a nonzero delta somewhere in the active steps.
  // The table holds signed code offsets. Base voltages (chXvoltage) are never modified.
  // If the trigger interrupt already latched a preloaded step 0, playback continues
  // after it; the base codes were worked out when that step was staged and nothing can
  // have changed since (every serial command cancels the preload first).
  bool firstStepDone = preloadConsume();
  long int *baseCode = mcPTBaseCode;
  if (!firstStepDone) {
    for (int ch = 1; ch <= 24; ch++) {
      if (mcPTNonzeroCount[ch] > 0) baseCode[ch] = voltageToDACcode(ch, getDACvoltage(ch));
    }
  }
  if (!firstStepDone) ldacIdle(); // LDAC HIGH: loads below are staged until ldacPulse() (it already is HIGH after the interrupt's pulse)

  unsigned long loopStartMicros = micros();
  int firstIndex = 0;
  if (firstStepDone && mcPTNumSteps > 0) {
    // Step 0: outputs and markers were set by the trigger interrupt. Only the dwell is left.
    unsigned long dwellTime = (unsigned long)mcPulseTable[0][0];
    if (dwellTime > 0) {
      unsigned long offset = syncDwellOffsetLUT[mcPTLoadCount[0]];
      if (dwellTime > offset) delayMicroseconds(dwellTime - offset);
    }
    firstIndex = 1;
  }
  for (int timeindex = firstIndex; timeindex < mcPTNumSteps; timeindex++) {
    // Load ONLY the channels whose value changes at this step. The list was worked
    // out when the table was written (mcPTLoadMask), so there is nothing to compare
    // here: the loop body runs once per channel that is actually loaded. Channels
    // that are not loaded keep the value they already hold through the LDAC pulse.
    unsigned long loadMask = mcPTLoadMask[timeindex];
    while (loadMask != 0) {
      int ch = __builtin_ctzl(loadMask) + 1;   // lowest set bit -> channel number
      loadMask &= loadMask - 1;                // clear that bit
      long int code = baseCode[ch] + mcPulseTable[ch][timeindex];
      if (code < 0) code = 0;
      if (code > DAC_MAX_CODE) code = DAC_MAX_CODE;
      long int value = code << (20 - MAX_RESOLUTION);
      AD5791_SetRegisterValue(ch, AD5791_REG_DAC, value);
    }
    ldacPulse(); // all loaded channels update simultaneously

    // Set marker DIO outputs from rows 25-28
    digitalWrite(marker1pin, mcPulseTable[25][timeindex]);
    digitalWrite(marker2pin, mcPulseTable[26][timeindex]);
    digitalWrite(marker3pin, mcPulseTable[27][timeindex]);
    digitalWrite(marker4pin, mcPulseTable[28][timeindex]);

    // Dwell, compensated for the number of channels this step loaded (one array read)
    unsigned long dwellTime = (unsigned long)mcPulseTable[0][timeindex];
    if (dwellTime > 0) {
      unsigned long offset = syncDwellOffsetLUT[mcPTLoadCount[timeindex]];
      if (dwellTime > offset) delayMicroseconds(dwellTime - offset);
    }
  }
  mcPTLastLoopMicros = micros() - loopStartMicros;

  // Restore: only channels that are away from base after the last step need a write.
  // Markers are left at their last-set state (they persist between triggers).
  if (mcPTNumSteps > 0) {
    int last = mcPTNumSteps - 1;
    for (int ch = 1; ch <= 24; ch++) {
      if (mcPTNonzeroCount[ch] > 0 && mcPulseTable[ch][last] != 0) {
        AD5791_SetRegisterValue(ch, AD5791_REG_DAC, baseCode[ch] << (20 - MAX_RESOLUTION));
      }
    }
  }
  ldacPulse();
}

// --- Safe dwell for virtual sweeps (accounts for 2x SPI overhead) ---
void safeVirtualDwell(unsigned long requestedDwell) {
  if (requestedDwell > virtualDwellOffset) {
    delayMicroseconds(requestedDwell - virtualDwellOffset);
  }
}

// ============================================================================
// --- Multi-channel triggered sweeps (SETSWEEPMCHAN / SET2DSWEEPMCHAN) ---
// See the description above parseMChanSweepGroup() in CommandLine.h.
// ============================================================================

// Stages every channel of a sweep group at point i (0 .. points-1). Does NOT pulse LDAC.
// Linear interpolation; the first and last points are exactly start and stop.
void loadMChanSweepPoint(MChanSweepGroup * g, int i) {
  int last = g->points - 1;
  for (int k = 0; k < g->numCh; k++) {
    double v;
    if (i <= 0)         v = g->startV[k];
    else if (i >= last) v = g->stopV[k];
    else                v = g->startV[k] + (g->stopV[k] - g->startV[k]) * (double)i / (double)last;
    loadDACvoltage(g->ch[k], v);
  }
}

// Fills in the precomputed part of a sweep group (called when the sweep is configured).
// The DAC code is a linear function of voltage, so stepping the exact code by a constant
// amount per point gives the same codes as converting each interpolated voltage, without
// any floating-point work while the sweep runs.
void prepareMChanSweepGroup(MChanSweepGroup * g) {
  int last = g->points - 1;
  for (int k = 0; k < g->numCh; k++) {
    int ch = g->ch[k];
    // far-out-of-range voltages are limited so the fixed-point values cannot overflow;
    // anything beyond +/-9.99 V is clamped at each point anyway
    double s = g->startV[k]; if (s > 100.0) s = 100.0; if (s < -100.0) s = -100.0;
    double e = g->stopV[k];  if (e > 100.0) e = 100.0; if (e < -100.0) e = -100.0;
    long long a = (long long)(voltageToDACcodeExact(ch, s) * 4294967296.0);
    long long b = (long long)(voltageToDACcodeExact(ch, e) * 4294967296.0);
    g->accStart[k] = a;
    g->accStep[k] = (last > 0) ? (b - a) / last : 0;
    g->minCode[k] = voltageToDACcode(ch, -9.99);
    g->maxCode[k] = voltageToDACcode(ch, 9.99);
    g->startValue[k] = voltageToDACcode(ch, g->startV[k]) << (20 - MAX_RESOLUTION);
    g->stopValue[k]  = voltageToDACcode(ch, g->stopV[k])  << (20 - MAX_RESOLUTION);
  }
}

// Stages every channel of a group at point i using the precomputed values. acc[] must hold
// accStart + i * accStep for each channel on entry and is advanced to the next point.
// The first and last points are exactly the SETVOLT codes of start and stop. Does NOT pulse LDAC.
void loadMChanSweepPointFast(MChanSweepGroup * g, long long * acc, int i) {
  int last = g->points - 1;
  for (int k = 0; k < g->numCh; k++) {
    long int value;
    if (i <= 0) value = g->startValue[k];
    else if (i >= last) value = g->stopValue[k];
    else {
      long int code = (long int)(acc[k] >> 32);
      if (code < g->minCode[k]) code = g->minCode[k];
      if (code > g->maxCode[k]) code = g->maxCode[k];
      value = code << (20 - MAX_RESOLUTION);
    }
    acc[k] += g->accStep[k];
    AD5791_SetRegisterValue(g->ch[k], AD5791_REG_DAC, value);
  }
}

// 1D: for each point load all channels, one LDAC pulse, dwell. Then all back to start.
void executeSweepMChan() {
  MChanSweepGroup * g = &sweepMChanConfig.group;
  long long acc[24];
  for (int k = 0; k < g->numCh; k++) acc[k] = g->accStart[k];
  int markers[4] = { digitalRead(marker1pin), digitalRead(marker2pin), digitalRead(marker3pin), digitalRead(marker4pin) };
  unsigned long offset = syncDwellOffsetLUT[g->numCh];
  bool firstDone = preloadConsume();   // point 0 already latched by the trigger interrupt?

  if (!firstDone) ldacIdle(); // LDAC HIGH: loads below are staged until ldacPulse() (already HIGH after the interrupt's pulse)
  for (int i = 0; i < g->points; i++) {
    if (i == 0 && firstDone) {
      for (int k = 0; k < g->numCh; k++) acc[k] += g->accStep[k];   // keep the interpolation in step
    } else {
      loadMChanSweepPointFast(g, acc, i);
      ldacPulse();                     // all channels of the group step together
    }
    holdMarkers(markers);
    if (g->dwell > offset) delayMicroseconds(g->dwell - offset);
  }
  loadMChanSweepPoint(g, 0);           // return every channel to its start voltage (also sets the tracked voltages)
  ldacPulse();
}

// 2D raster: outer group is the slow axis, inner group the fast axis.
void execute2DSweepMChan() {
  MChanSweepGroup * in  = &sweep2DMChanConfig.inner;
  MChanSweepGroup * out = &sweep2DMChanConfig.outer;
  long long accIn[24], accOut[24];
  for (int k = 0; k < out->numCh; k++) accOut[k] = out->accStart[k];
  int markers[4] = { digitalRead(marker1pin), digitalRead(marker2pin), digitalRead(marker3pin), digitalRead(marker4pin) };
  unsigned long innerOffset = syncDwellOffsetLUT[in->numCh];
  bool firstDone = preloadConsume();   // first outer point already latched by the trigger interrupt?

  if (!firstDone) ldacIdle(); // LDAC HIGH: loads below are staged until ldacPulse() (already HIGH after the interrupt's pulse)
  for (int o = 0; o < out->points; o++) {
    int numLoaded = out->numCh;
    for (int k = 0; k < in->numCh; k++) accIn[k] = in->accStart[k];
    if (o == 0 && firstDone) {
      for (int k = 0; k < out->numCh; k++) accOut[k] += out->accStep[k];   // keep the interpolation in step
      numLoaded += in->numCh;
    } else {
      loadMChanSweepPointFast(out, accOut, o);   // outer channels step together
      if (o == 0) {
        // First outer point: also put the inner channels at their start in the same
        // LDAC update, so the raster starts from a defined corner. (On later outer
        // points the inner channels are already at start from the reset below.)
        for (int k = 0; k < in->numCh; k++) AD5791_SetRegisterValue(in->ch[k], AD5791_REG_DAC, in->startValue[k]);
        numLoaded += in->numCh;
      }
      ldacPulse();
    }
    holdMarkers(markers);
    unsigned long outerOffset = syncDwellOffsetLUT[(numLoaded > 24) ? 24 : numLoaded];
    if (out->dwell > outerOffset) delayMicroseconds(out->dwell - outerOffset);

    for (int i = 0; i < in->points; i++) {
      loadMChanSweepPointFast(in, accIn, i);   // inner channels step together
      ldacPulse();
      holdMarkers(markers);
      if (in->dwell > innerOffset) delayMicroseconds(in->dwell - innerOffset);
    }

    // inner channels back to start before the next outer step
    for (int k = 0; k < in->numCh; k++) AD5791_SetRegisterValue(in->ch[k], AD5791_REG_DAC, in->startValue[k]);
    ldacPulse();
  }
  loadMChanSweepPoint(out, 0);         // finally every channel of both groups back to start, together
  loadMChanSweepPoint(in, 0);          // (these also set the tracked voltages)
  ldacPulse();
}

// --- Virtual Sweep: dual-channel 1D sweep, both channels updated together (LDAC) ---
void executeVirtualSweep() {
  int ch1 = virtualSweepConfig.channel1;
  int ch2 = virtualSweepConfig.channel2;
  double startV1 = virtualSweepConfig.startV1;
  double stopV1 = virtualSweepConfig.stopV1;
  double startV2 = virtualSweepConfig.startV2;
  double stopV2 = virtualSweepConfig.stopV2;
  int pts = virtualSweepConfig.numPoints;
  unsigned long dwell = virtualSweepConfig.dwellPerPoint;

  if (pts < 2) pts = 2;
  double step1 = (stopV1 - startV1) / (double)(pts - 1);
  double step2 = (stopV2 - startV2) / (double)(pts - 1);
  bool firstDone = preloadConsume();          // point 0 already latched by the trigger interrupt?
  if (firstDone) preloadApplyTracking();

  if (!firstDone) ldacIdle(); // LDAC HIGH: loads below are staged until ldacPulse() (already HIGH after the interrupt's pulse)

  for (int i = 0; i < pts; i++) {
    // Stage both channels, then update them at the same instant
    if (!(i == 0 && firstDone)) {
      loadDACvoltage(ch1, startV1 + i * step1);
      loadDACvoltage(ch2, startV2 + i * step2);
      ldacPulse();
    }
    if (dwell > 0) {
      safeVirtualDwell(dwell);
    }
  }

  // Return both channels to start voltages (together)
  loadDACvoltage(ch1, startV1);
  loadDACvoltage(ch2, startV2);
  ldacPulse();
}

// --- Virtual 2D Sweep: quad-channel 2D raster, each channel pair updated together (LDAC) ---
void executeVirtual2DSweep() {
  int innerCh1 = virtual2DSweepConfig.innerCh1;
  int innerCh2 = virtual2DSweepConfig.innerCh2;
  double innerStartV1 = virtual2DSweepConfig.innerStartV1;
  double innerStopV1 = virtual2DSweepConfig.innerStopV1;
  double innerStartV2 = virtual2DSweepConfig.innerStartV2;
  double innerStopV2 = virtual2DSweepConfig.innerStopV2;
  int innerPts = virtual2DSweepConfig.innerPoints;
  unsigned long innerDwell = virtual2DSweepConfig.innerDwell;

  int outerCh1 = virtual2DSweepConfig.outerCh1;
  int outerCh2 = virtual2DSweepConfig.outerCh2;
  double outerStartV1 = virtual2DSweepConfig.outerStartV1;
  double outerStopV1 = virtual2DSweepConfig.outerStopV1;
  double outerStartV2 = virtual2DSweepConfig.outerStartV2;
  double outerStopV2 = virtual2DSweepConfig.outerStopV2;
  int outerPts = virtual2DSweepConfig.outerPoints;
  unsigned long outerDwell = virtual2DSweepConfig.outerDwell;

  if (innerPts < 2) innerPts = 2;
  if (outerPts < 2) outerPts = 2;

  double innerStep1 = (innerStopV1 - innerStartV1) / (double)(innerPts - 1);
  double innerStep2 = (innerStopV2 - innerStartV2) / (double)(innerPts - 1);
  double outerStep1 = (outerStopV1 - outerStartV1) / (double)(outerPts - 1);
  double outerStep2 = (outerStopV2 - outerStartV2) / (double)(outerPts - 1);
  bool firstDone = preloadConsume();          // first outer point already latched by the trigger interrupt?
  if (firstDone) preloadApplyTracking();

  if (!firstDone) ldacIdle(); // LDAC HIGH: loads below are staged until ldacPulse() (already HIGH after the interrupt's pulse)

  for (int o = 0; o < outerPts; o++) {
    // Set outer channels (together)
    if (!(o == 0 && firstDone)) {
      loadDACvoltage(outerCh1, outerStartV1 + o * outerStep1);
      loadDACvoltage(outerCh2, outerStartV2 + o * outerStep2);
      ldacPulse();
    }
    if (outerDwell > 0) {
      safeVirtualDwell(outerDwell);
    }

    // Inner sweep
    for (int i = 0; i < innerPts; i++) {
      loadDACvoltage(innerCh1, innerStartV1 + i * innerStep1);
      loadDACvoltage(innerCh2, innerStartV2 + i * innerStep2);
      ldacPulse();
      if (innerDwell > 0) {
        safeVirtualDwell(innerDwell);
      }
    }

    // Reset inner channels to start before next outer step (together)
    loadDACvoltage(innerCh1, innerStartV1);
    loadDACvoltage(innerCh2, innerStartV2);
    ldacPulse();
  }

  // Return all four channels to start voltages (together)
  loadDACvoltage(outerCh1, outerStartV1);
  loadDACvoltage(outerCh2, outerStartV2);
  loadDACvoltage(innerCh1, innerStartV1);
  loadDACvoltage(innerCh2, innerStartV2);
  ldacPulse();
}


bool firstloop=0;// this flag can be set to 1 to init dacs to zero on reset.
// ============================================================================
// --- First-step preload (all triggered modes) ---
// ============================================================================
// The first update of the enabled mode is collected into a small list, checked, and
// then written to the DAC input registers without an LDAC pulse.
static int plN;                    // entries collected
static uint8_t plCh[48];
static unsigned long plValue[48];  // DAC register word
static bool plTrack[48];           // true: the normal path would also set the tracked voltage
static double plV[48];

void plAddVoltage(int ch, double v) {           // what setDACvoltage / loadDACvoltage would write
  if (ch < 1 || ch > 24 || v != v || plN >= 48) return;
  if (v > 9.99) v = 9.99;
  if (v < -9.99) v = -9.99;
  plCh[plN] = ch; plValue[plN] = voltageToDACcode(ch, v) << (20 - MAX_RESOLUTION); plTrack[plN] = true; plV[plN] = v; plN++;
}
void plAddValue(int ch, unsigned long value) {  // a raw register word, no tracking
  if (ch < 1 || ch > 24 || plN >= 48) return;
  plCh[plN] = ch; plValue[plN] = value; plTrack[plN] = false; plN++;
}

// Collect the first update of whichever triggered mode is enabled. Returns false when
// there is nothing to preload (no mode enabled, nothing configured, empty table ...).
bool preloadCollect() {
  plN = 0;
  preloadPulse = true;
  preloadMarkerMask = 0;
  if (triggeredPTMultiChanEnabled) {
    if (mcPTNumSteps <= 0) return false;
    for (int ch = 1; ch <= 24; ch++) {
      if (mcPTNonzeroCount[ch] > 0) mcPTBaseCode[ch] = voltageToDACcode(ch, getDACvoltage(ch));
    }
    unsigned long mask = mcPTLoadMask[0];
    while (mask != 0) {
      int ch = __builtin_ctzl(mask) + 1;
      mask &= mask - 1;
      long int code = mcPTBaseCode[ch] + mcPulseTable[ch][0];
      if (code < 0) code = 0;
      if (code > DAC_MAX_CODE) code = DAC_MAX_CODE;
      plAddValue(ch, code << (20 - MAX_RESOLUTION));
    }
    preloadMarker[0] = mcPulseTable[25][0] ? HIGH : LOW;
    preloadMarker[1] = mcPulseTable[26][0] ? HIGH : LOW;
    preloadMarker[2] = mcPulseTable[27][0] ? HIGH : LOW;
    preloadMarker[3] = mcPulseTable[28][0] ? HIGH : LOW;
    preloadMarkerMask = 0x0F;
    return true;
  }
  if (triggerPTEnabled) {
    if (ptLength <= 0) return false;
    int ch = pulseTable[0].channel;
    if (ch >= 25 && ch <= 28) {              // entry 0 is a marker: no DAC write, no LDAC pulse
      preloadPulse = false;
      preloadMarker[ch - 25] = (pulseTable[0].voltage != 0) ? HIGH : LOW;
      preloadMarkerMask = 1 << (ch - 25);
      return true;
    }
    if (ch < 1 || ch > 24) return false;     // unset entry: the normal path skips it
    plAddVoltage(ch, pulseTable[0].voltage);
    return plN == 1;
  }
  if (triggerSweepEnabled) {
    if (!sweepConfig.configured || sweepConfig.numPoints < 2) return false;
    plAddVoltage(sweepConfig.channel, sweepConfig.startVoltage);
    return plN == 1;
  }
  if (trigger2DSweepEnabled) {
    if (!sweep2DConfig.configured || sweep2DConfig.innerPoints < 2 || sweep2DConfig.outerPoints < 2) return false;
    plAddVoltage(sweep2DConfig.outerChannel, sweep2DConfig.outerStartV);
    return plN == 1;
  }
  if (triggerVirtualSweepEnabled) {
    plAddVoltage(virtualSweepConfig.channel1, virtualSweepConfig.startV1);
    plAddVoltage(virtualSweepConfig.channel2, virtualSweepConfig.startV2);
    return plN == 2;
  }
  if (triggerVirtual2DSweepEnabled) {
    plAddVoltage(virtual2DSweepConfig.outerCh1, virtual2DSweepConfig.outerStartV1);
    plAddVoltage(virtual2DSweepConfig.outerCh2, virtual2DSweepConfig.outerStartV2);
    return plN == 2;
  }
  if (triggerSweepMChanEnabled) {
    MChanSweepGroup * g = &sweepMChanConfig.group;
    if (!sweepMChanConfig.configured || g->points < 1 || g->numCh < 1) return false;
    for (int k = 0; k < g->numCh; k++) plAddValue(g->ch[k], g->startValue[k]);
    return true;
  }
  if (trigger2DSweepMChanEnabled) {
    MChanSweepGroup * in = &sweep2DMChanConfig.inner;
    MChanSweepGroup * out = &sweep2DMChanConfig.outer;
    if (!sweep2DMChanConfig.configured || out->points < 1 || out->numCh < 1) return false;
    for (int k = 0; k < out->numCh; k++) plAddValue(out->ch[k], out->startValue[k]);
    for (int k = 0; k < in->numCh; k++) plAddValue(in->ch[k], in->startValue[k]);
    return true;
  }
  return false;
}

bool preloadWanted() {
  return preloadEnabled && !preloadStaged && !preloadRetryBlocked && !triggerFired &&
         (triggeredPTMultiChanEnabled || triggerPTEnabled || triggerSweepEnabled || trigger2DSweepEnabled ||
          triggerVirtualSweepEnabled || triggerVirtual2DSweepEnabled || triggerSweepMChanEnabled || trigger2DSweepMChanEnabled);
}

// Write the first update of the enabled mode to the DAC input registers WITHOUT pulsing
// LDAC, then let the trigger interrupt latch it. Main loop only.
void preloadFirstStep() {
  if (!preloadCollect()) { preloadRetryBlocked = true; return; }
  // Every channel must have a known output value to go back to (it has been written at
  // least once since power-up). If not, leave this trigger to the normal path.
  for (int k = 0; k < plN; k++) {
    if (!(dacShadowValid & (1UL << (plCh[k] - 1)))) { preloadRetryBlocked = true; return; }
  }
  ldacIdle();
  preloadMask = 0;
  preloadTrackN = 0;
  preloadStaged = true;
  for (int k = 0; k < plN; k++) {
    int ch = plCh[k];
    unsigned long bit = 1UL << (ch - 1);
    if (!(preloadMask & bit)) { preloadRestore[ch] = dacShadow[ch]; preloadMask |= bit; }   // what the channel outputs now
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, plValue[k]);
    if (plTrack[k]) { preloadTrackCh[preloadTrackN] = ch; preloadTrackV[preloadTrackN] = plV[k]; preloadTrackN++; }
  }
  // Arm only if no trigger slipped in while staging. If one did, it takes the normal
  // path: the first update is written again (same values) and latched by the main loop.
  noInterrupts();
  if (!triggerFired) preloadArmed = true;
  interrupts();
}

// Undo a preload: put the value that is on the output back into every staged input
// register, so that the next LDAC pulse (from whatever command follows) changes nothing
// on them. If the trigger interrupt has already latched the update there is nothing to
// undo. Main loop only; called before every serial command is executed.
void preloadCancel() {
  noInterrupts();
  preloadArmed = false;
  bool fired = preloadFired;
  interrupts();
  preloadRetryBlocked = false;          // the command may change what can be preloaded
  if (fired || !preloadStaged) return;
  unsigned long mask = preloadMask;
  while (mask != 0) {
    int ch = __builtin_ctzl(mask) + 1;
    mask &= mask - 1;
    AD5791_SetRegisterValue(ch, AD5791_REG_DAC, preloadRestore[ch]);
  }
  preloadStaged = false;
  preloadMask = 0;
  preloadTrackN = 0;
}

// Called at the start of every triggered waveform. Returns true if the trigger interrupt
// has already latched the first update (the waveform then continues after it). Either
// way nothing counts as staged any more: the values are on the outputs, or the first
// update below writes the same channels again with the same values.
bool preloadConsume() {
  noInterrupts();
  bool fired = preloadFired;
  preloadFired = false;
  preloadArmed = false;
  interrupts();
  preloadStaged = false;
  preloadMask = 0;
  if (!fired) preloadTrackN = 0;
  return fired;
}

// After a latched first update: set the tracked voltages it would have set.
void preloadApplyTracking() {
  for (int k = 0; k < preloadTrackN; k++) trackDACvoltage(preloadTrackCh[k], preloadTrackV[k]);
  preloadTrackN = 0;
}

// Play the waveform of the enabled triggered mode once. rearm: stage the first step
// again afterwards (still inside the hold-off, so no trigger is accepted while staging).
void serviceTrigger(bool rearm) {
  triggerFired = false;
  executingWaveform = true;  // prevent ISR from re-triggering during playback

  if (triggerPTEnabled) {
    executePulseTable();
  } else if (triggerSweepEnabled) {
    executeSweep();
  } else if (trigger2DSweepEnabled) {
    execute2DSweep();
  } else if (triggeredPTMultiChanEnabled) {
    executeTriggeredPTMultiChan();
  } else if (triggerVirtualSweepEnabled) {
    executeVirtualSweep();
  } else if (triggerVirtual2DSweepEnabled) {
    executeVirtual2DSweep();
  } else if (triggerSweepMChanEnabled) {
    executeSweepMChan();
  } else if (trigger2DSweepMChanEnabled) {
    execute2DSweepMChan();
  }

  preloadRetryBlocked = false;   // the waveform may have changed what can be preloaded (e.g. written a channel for the first time)
  if (rearm && !SerialUSB.available() && preloadWanted()) preloadFirstStep();

  delayMicroseconds(triggerHoldoffUs);  // holdoff to suppress bounce
  executingWaveform = false;
}

void loop() {

//Serial.print("\n");
if(firstloop){
  initDACS();
  //Serial.print("DACs initialized. Please enter a command.");
  firstloop=0;
  setDACvoltage(1, 00);
  delay(10);
  setDACvoltage(2, 0);
  delay(10);
  setDACvoltage(3, 0);
  delay(10);
  setDACvoltage(4, 0);
  delay(10);
  setDACvoltage(5, 0);
  delay(10);
  setDACvoltage(6, 0);
  delay(10);
  setDACvoltage(7, 0);
  delay(10);
  setDACvoltage(8, 0);
  delay(10);
  setDACvoltage(9, 0);
  delay(10);
  setDACvoltage(10, 0);
  delay(10);
  setDACvoltage(11, 0);
  delay(10);
  setDACvoltage(12, 0);
  delay(10);
  setDACvoltage(13, 0);
  delay(10);
  setDACvoltage(14, 0);
  delay(10);
  setDACvoltage(15, 0);
  delay(10);
  setDACvoltage(16, 0);
  delay(10);
  setDACvoltage(17,0);
  delay(10);
  setDACvoltage(18, 0);
  delay(10);
  setDACvoltage(19, 0);
  delay(10);
  setDACvoltage(20, 0);
  delay(10);
  setDACvoltage(21, 0);
  delay(10);
  setDACvoltage(22, 0);
  delay(10);
  setDACvoltage(23, 0);
  delay(10);
  setDACvoltage(24, 0);
}

// --- STEP 1: Check for trigger flag (from hardware ISR or software *TRG) ---
if (triggerFired) serviceTrigger(true);

// --- STEP 2: Process serial commands ---
// Serial is processed BEFORE pulse spec so SETVOLT updates chXvoltage
// before the next pulse cycle reads it.
bool received = getCommandLineFromSerialPort(CommandLine);
if (received) {
  // A preloaded first step must never be latched by a command's own LDAC pulse:
  // write the staged registers back first. If the trigger interrupt got in just
  // before, step 0 is already on the outputs; finish that waveform, then run the command.
  preloadCancel();
  if (preloadFired) serviceTrigger(false);
  DoMyCommand(CommandLine);
}

// --- STEP 3: Check trigger again (catches *TRG from serial in step 2) ---
if (triggerFired) serviceTrigger(true);

// --- STEP 3b: stage the first update of the enabled triggered mode for the next trigger ---
if (!SerialUSB.available() && preloadWanted()) preloadFirstStep();

// --- STEP 4: PULSESPEC continuous mode ---
if (pulseSpecEnabled) {
  executePulseSpec();
}

// --- STEP 5: SYNCPULSESPEC continuous mode ---
if (syncPulseSpecEnabled) {
  executeSyncPulseSpec();
}

}   
// Reading from command line. I should probably make this its own function. later.
//char   CommandLine[26]; // assume command line buffer length = 25 

 


  // setDACvoltage(chanInt, argFl);
