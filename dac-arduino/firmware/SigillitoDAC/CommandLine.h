#include <string.h>
#include <stdlib.h>

//this following macro is good for debugging, e.g.  print2("myVar= ", myVar);
#define print2(x,y) (SerialUSB.print(x), SerialUSB.println(y))


#define CR '\r'
#define LF '\n'
#define BS '\b'
#define NULLCHAR '\0'
#define SPACE ' '

#ifndef FUNCTIONS_H_INCLUDED
#define FUNCTIONS_H_INCLUDED
  int setDACvoltage(int channel, double voltage);  // Function prototype, its declaration
  double getDACvoltage(int channel);  // Function prototype, its declaration
  int initDACS();
  int prailDACS();
  int nrailDACS();
  int setDACcode(int channel, long int code);
  long AD5791_SetRegisterValue(int channel, unsigned char registerAddress, unsigned long registerValue);
  // --- NEW: pulse table and sweep execution functions defined in .ino ---
  void executePulseTable();
  void executeSweep();
  void execute2DSweep();
  void executePulseSpec();
  void executeSyncPulseSpec();
  void loadAllChannelsWithDeltas(int phase);
  int loadChannelsWithDeltas(int phase, unsigned long channelMask);  // returns number of channels loaded
  void executeTriggeredPTMultiChan();
  void safeDwell(unsigned long requestedDwell);
  void safeDwellAllCh(unsigned long requestedDwell);
  int loadDACvoltage(int channel, double voltage);   // stage a voltage WITHOUT latching (caller must ldacPulse())
  void reloadAllBaseVoltages();                      // re-latch all 24 channels at their tracked voltage in one LDAC update
  void reloadBaseVoltages(unsigned long channelMask); // same, only for the channels in the mask (bit ch-1)
  void safeDwellSync(unsigned long requestedDwell, int numLoaded);
  bool parseWholeNumber(const char * tok, long * out);
  bool parseVoltage(const char * tok, double * out);
  void zeroptmcSilent();
  int setMCPTvalue(int channel, int index, double value);
  void recountMCPTActiveChannels();
  void executeSweepMChan();
  void execute2DSweepMChan();
  struct MChanSweepGroup;
  void prepareMChanSweepGroup(MChanSweepGroup * g);
#endif

// --- Pin definition needed by CommandLine.h functions (also used in .ino) ---
const int ldac1 = 13;

// ============================================================================
// --- LDAC handling (rev: LDAC-always-latched) ---
// LDAC idles HIGH. A write to a DAC register only STAGES the new value in the
// chip's input register; the output changes when LDAC is pulsed LOW. EVERY
// function that changes an output finishes with ldacPulse(), so there is no
// "transparent" vs "held" mode to switch between and no state in which a
// staged value is left waiting for a later event.
//   single-channel update : load 1 channel,  ldacPulse()
//   synchronized update   : load N channels, ldacPulse()  (all N change together)
// ldacPulse() is also safe if LDAC is ever found LOW: the staged value has then
// already been output at the SYNC rising edge and the pulse simply returns
// LDAC to its idle HIGH state.
// ============================================================================
// LDAC_PULSE_EXTRA_US: extra time (us) to hold LDAC LOW. 0 = just the two pin writes
// (roughly 1 us on a Due, far longer than the AD5791 needs). Only raise it if a scope
// shows the LDAC pulse is not reaching the DACs cleanly (e.g. slow isolators or buffers
// in the LDAC line). It adds directly to the time of every output update.
#define LDAC_PULSE_EXTRA_US 0
inline void ldacIdle()  { digitalWrite(ldac1, HIGH); }
inline void ldacPulse() {
  digitalWrite(ldac1, LOW);
  if (LDAC_PULSE_EXTRA_US > 0) delayMicroseconds(LDAC_PULSE_EXTRA_US);
  digitalWrite(ldac1, HIGH);
}

// --- Marker DIO pin definitions (also used in .ino for pinMode) ---
// These must match the marker pin definitions in the .ino
const int marker1pin_h = 14;
const int marker2pin_h = 15;
const int marker3pin_h = 16;
const int marker4pin_h = 17;

// --- DAC resolution constant ---
// Change this to switch between 20-bit (1048575 = 2^20-1) and 18-bit (262143 = 2^18-1) mode.
// Must match MAX_RESOLUTION in the .ino file.
#define DAC_MAX_CODE 1048575L  // 2^20 - 1 for 20-bit DACs, use 262143L for 18-bit

// --- Multi-channel pulse table globals (shared between .ino and CommandLine.h) ---
// DELTA-BASED: Row 0 = dwell times (us), Rows 1-24 = signed DAC code OFFSETS
// (delta from each channel's base voltage; 0 = no change), Rows 25-28 = marker states (0 or 1)
#define MC_PT_MAX_STEPS 500
long int mcPulseTable[29][MC_PT_MAX_STEPS]; // rows 0 = time, 1-24 = delta codes, 25-28 = markers
int mcPTNumSteps = 0; // number of active time steps

// --- Active-channel bookkeeping for the multi-channel pulse table ---
// mcPTNonzeroCount[ch] = number of NONZERO delta entries of DAC channel ch within
// the active steps [0, mcPTNumSteps). A channel whose count is 0 never moves
// during the table, so executeTriggeredPTMultiChan() does not load it at all.
// Kept up to date in O(1) by setMCPTvalue(), and recounted by MCPTSTEPS/ZEROPTMC,
// so nothing has to be scanned when the trigger arrives.
int mcPTNonzeroCount[25] = {0};

// --- Per-step load list for the multi-channel pulse table ---
// mcPTLoadMask[t]  : bit (ch-1) is set if channel ch has to be loaded at step t, i.e. its
//                    delta at step t differs from its delta at step t-1 (for step 0: differs
//                    from 0, because the channel sits at its base voltage before the table).
// mcPTLoadCount[t] : number of bits set in mcPTLoadMask[t]; picks the dwell offset for the step.
// Both are kept up to date as the table is written (two bits per SETPTMC), so nothing has
// to be compared or counted while the waveform is running.
unsigned long mcPTLoadMask[MC_PT_MAX_STEPS];
// Duration (us) of the step loop of the most recent multi-channel pulse table run, timed by
// the MCU from just before the first step's loads to the end of the last step's dwell.
// Used by the TESTTIMING commands; costs two micros() calls per trigger, nothing per step.
unsigned long mcPTLastLoopMicros = 0;
uint8_t mcPTLoadCount[MC_PT_MAX_STEPS];

void updateMCPTLoadBit(int channel, int t) {
  if (t < 0 || t >= MC_PT_MAX_STEPS) return;
  long int prev = (t > 0) ? mcPulseTable[channel][t - 1] : 0;
  unsigned long bit = 1UL << (channel - 1);
  bool need = (mcPulseTable[channel][t] != prev);
  bool have = (mcPTLoadMask[t] & bit) != 0;
  if (need && !have) { mcPTLoadMask[t] |= bit;  mcPTLoadCount[t]++; }
  if (!need && have) { mcPTLoadMask[t] &= ~bit; mcPTLoadCount[t]--; }
}

void recountMCPTActiveChannels() {
  for (int ch = 1; ch <= 24; ch++) {
    int n = 0;
    for (int t = 0; t < mcPTNumSteps; t++) {
      if (mcPulseTable[ch][t] != 0) n++;
    }
    mcPTNonzeroCount[ch] = n;
  }
}

// --- Dwell offsets (used by both .ino execute functions and CommandLine.h HELP) ---
unsigned long dwellOffset = 50; // default 50us, adjustable via SETDWELLOFFSET command
// --- Dwell offset for LDAC-synchronized updates (pulse table, SYNCPULSESPEC, multi-channel sweeps) ---
// The time one update takes depends on how many channels it loads. It is calibrated
// at two points and interpolated linearly in between:
//   oneChannelSyncDwellOffset : overhead (us) of an update that loads  1 channel
//   allChannelDwellOffset     : overhead (us) of an update that loads 24 channels
//   offset(n) = one + (all - one) * (n - 1) / 23        (n = channels loaded, 0..24)
// Both can be set at run time with SETSYNCDWELLOFFSET one,all.
// The interpolation is done once, into syncDwellOffsetLUT[], whenever a calibration
// value changes, so finding the offset during a waveform is a single array read.
// Defaults measured on SN304 with TESTTIMING1 / TESTTIMINGALL (8 Dec 2026): 29.14 us and 383.7 us,
// i.e. 13.7 us fixed + 15.4 us per channel. Re-measure with TESTTIMING if the hardware or SPI clock changes.
unsigned long oneChannelSyncDwellOffset = 29;  // us, update that loads 1 channel
unsigned long allChannelDwellOffset = 384;     // us, update that loads 24 channels
unsigned long syncDwellOffsetLUT[25];        // [n] = offset in us for n channels loaded; filled by rebuildSyncDwellLUT()

void rebuildSyncDwellLUT() {
  long one = (long)oneChannelSyncDwellOffset;
  long all = (long)allChannelDwellOffset;
  for (int n = 0; n <= 24; n++) {
    // n = 0 (a step that loads nothing) is the same line extended one channel down
    long num = (all - one) * (long)(n - 1);
    long v = one + ((num >= 0) ? (num + 11L) / 23L : -((-num + 11L) / 23L));   // rounded to the nearest us
    if (v < 0) v = 0;
    syncDwellOffsetLUT[n] = (unsigned long)v;
  }
}

// --- MC PT helper functions (defined here so they share the globals above) ---
// Rail calibration values are identical across all banks (9.991719 / -9.991907, measured 8 Dec 2026).
// They must match bank1prail/bank1nrail etc. in the .ino.
const double mcpt_posrail = 9.991719;
const double mcpt_negrail = -9.991907;

// channel 0 = time in us
// channels 1-24 = delta voltage (converted to a signed DAC code offset)
// channels 25-28 = marker state (0 or 1)
int setMCPTvalue(int channel, int index, double value) {
  if (index < 0 || index >= MC_PT_MAX_STEPS) return -1;
  if (channel < 0 || channel > 28) return -1;
  if (channel == 0) {
    if (value < 0) value = 0;
    mcPulseTable[0][index] = (long int)value; // time in microseconds
  } else if (channel <= 24) {
    // Delta voltage: limit to the full output span, then convert to a code offset
    double span = mcpt_posrail - mcpt_negrail;
    double deltaV = value;
    if (deltaV > span) deltaV = span;
    if (deltaV < -span) deltaV = -span;
    long int newCode = lround(DAC_MAX_CODE * deltaV / span);
    if (index < mcPTNumSteps) {
      // keep the active-channel count in step with the table
      if (mcPulseTable[channel][index] != 0) mcPTNonzeroCount[channel]--;
      if (newCode != 0) mcPTNonzeroCount[channel]++;
    }
    mcPulseTable[channel][index] = newCode;
    updateMCPTLoadBit(channel, index);       // does this step now differ from the one before it?
    updateMCPTLoadBit(channel, index + 1);   // does the next step now differ from this one?
  } else {
    // Marker channel (25-28): store as 0 or 1
    mcPulseTable[channel][index] = (value != 0) ? 1 : 0;
  }
  return 0;
}

long int getMCPTvalue(int channel, int index) {
  if (index < 0 || index >= MC_PT_MAX_STEPS) return 0;
  if (channel < 0 || channel > 28) return 0;
  return mcPulseTable[channel][index];
}

// Returns the stored value in user units: time (us), delta (V), or marker (0/1)
double getMCPTvalueUser(int channel, int index) {
  long int raw = getMCPTvalue(channel, index);
  if (channel >= 1 && channel <= 24) {
    return (double)raw * (mcpt_posrail - mcpt_negrail) / DAC_MAX_CODE;
  }
  return (double)raw;
}



// 512 chars: a 24-channel MCHAN line with 10-digit voltages is ~400 chars. A line that is
// longer than this is rejected as a whole (see getCommandLineFromSerialPort), never truncated.
#define COMMAND_BUFFER_LENGTH        512                        //length of serial buffer for incoming commands
char   CommandLine[COMMAND_BUFFER_LENGTH + 1];                 //Read commands into this buffer from Serial.  +1 in length for a termination char

int currentchannel;
double newvoltage;
int verbosestatus;

const char *delimiters = ", \n:";                    //commands can be separated by return, space or comma, or :


// insert Identifier string here
const char *identify = "Sigillito DAC, 20 bit, firmware v11 (15 Dec 2026)";

/*****************************************************************************

  How to Use CommandLine:
    Create a sketch.  Look below for a sample setup and main loop code and copy and paste it in into the new sketch.

   Create a new tab.  (Use the drop down menu (little triangle) on the far right of the Arduino Editor.
   Name the tab CommandLine.h
   Paste this file into it.

  Test:
     Download the sketch you just created to your Arduino as usual and open the Serial Window.  Typey these commands followed by return:
      add 5, 10
      subtract 10, 5

    Look at the add and subtract commands included and then write your own!


*****************************************************************************
  Here's what's going on under the covers
*****************************************************************************
  Simple and Clear Command Line Interpreter

     This file will allow you to type commands into the Serial Window like,
        add 23,599
        blink 5
        playSong Yesterday

     to your sketch running on the Arduino and execute them.

     Implementation note:  This will use C strings as opposed to String Objects based on the assumption that if you need a commandLine interpreter,
     you are probably short on space too and the String object tends to be space inefficient.

   1)  Simple Protocol
         Commands are words and numbers either space or comma spearated
         The first word is the command, each additional word is an argument
         "\n" terminates each command

   2)  Using the C library routine strtok:
       A command is a word separated by spaces or commas.  A word separated by certain characters (like space or comma) is called a token.
       To get tokens one by one, I use the C lib routing strtok (part of C stdlib.h see below how to include it).
           It's part of C language library <string.h> which you can look up online.  Basically you:
              1) pass it a string (and the delimeters you use, i.e. space and comman) and it will return the first token from the string
              2) on subsequent calls, pass it NULL (instead of the string ptr) and it will continue where it left off with the initial string.
        I've written a couple of basic helper routines:
            readNumber: uses strtok and atoi (atoi: ascii to int, again part of C stdlib.h) to return an integer.
              Note that atoi returns an int and if you are using 1 byte ints like uint8_t you'll have to get the lowByte().
            readWord: returns a ptr to a text word

   4)  DoMyCommand: A list of if-then-elses for each command.  You could make this a case statement if all commands were a single char.
      Using a word is more readable.
          For the purposes of this example we have:
              Add
              Subtract
              nullCommand
*/
/******************sample main loop code ************************************

  #include "CommandLine.h"

  void
  setup() {
  Serial.begin(115200);
  }

  void
  loop() {
  bool received = getCommandLineFromSerialPort(CommandLine);      //global CommandLine is defined in CommandLine.h
  if (received) DoMyCommand(CommandLine);
  }

**********************************************************************************/

/*************************************************************************************************************
     your Command Names Here
*/
const char *addCommandToken       = "add";                     //Modify here
const char *subtractCommandToken  = "sub";                     //Modify here
const char *channelCommandToken = "CH";                        //Used to set channel 
const char *chanreadCommandToken = "CH?";                       //Used to get channel 
const char *voltageCommandToken = "VOLT";                      //Used to set voltage
const char *voltreadCommandToken = "VOLT?";                    //Used to get voltage
const char *testCommandToken = "TEST";
const char *vgndCommandToken = "VGND";
const char *idCommandToken = "*IDN?";                          //Used to identify device
const char *helpCommandToken = "HELP";
const char *verboseCommandToken = "VERBOSE";                    //turn on or off verbose mode
const char *initCommandToken = "INIT";                    //Initialize the dac registers and set voltage output to zero volts
const char *volt2CommandToken = "SETVOLT";
const char *railpCommandToken = "PRAIL";
const char *railnCommandToken = "NRAIL";

// [shize]
struct Ramp {
  bool armed;
  int channel;
  double vStart;
  double vStep;
  int numPoints;
  int dwellingTime;
};

Ramp triggerISRramp;

const char *rampCommandToken = "RAMP"; // Used for ramping in raster scan
const char *unarmCommandToken = "UNARM"; // Used for avoid triggerISR and put ldac low

// --- NEW: Triggered sweep and pulse table command tokens ---
const char *triggerSweepCommandToken = "TRIGGERSWEEP";  // enable/disable triggered sweep mode
const char *triggerPTCommandToken = "TRIGGERPT";        // enable/disable triggered pulse table mode
const char *ptLengthCommandToken = "PTLENGTH";          // set pulse table length
const char *setPTCommandToken = "SETPT";                // set a pulse table entry
const char *clearPTCommandToken = "CLEARPT";            // clear the pulse table
const char *setSweepCommandToken = "SETSWEEP";          // define a sweep
const char *softTrigCommandToken = "*TRG";              // software trigger
const char *trigger2DSweepCommandToken = "TRIGGER2DSWEEP";  // enable/disable triggered 2D sweep mode
const char *set2DSweepCommandToken = "SET2DSWEEP";          // define a 2D sweep
const char *setDwellOffsetCommandToken = "SETDWELLOFFSET";  // set the programmable dwell offset
const char *setSyncDwellOffsetCommandToken = "SETSYNCDWELLOFFSET";  // set the 1-channel and 24-channel offsets for LDAC-synchronized updates

// --- Trigger mode state variables ---
// Only one of these can be active at a time
volatile bool triggerSweepEnabled = false;  // TRIGGERSWEEP mode
volatile bool triggerPTEnabled = false;     // TRIGGERPT mode
volatile bool trigger2DSweepEnabled = false; // TRIGGER2DSWEEP mode
volatile bool triggerVirtualSweepEnabled = false;    // TRIGGERVIRTUALSWEEP mode
volatile bool triggerVirtual2DSweepEnabled = false;   // TRIGGERVIRTUAL2DSWEEP mode
volatile bool triggerSweepMChanEnabled = false;       // TRIGGERSWEEPMCHAN mode (N-channel 1D sweep)
volatile bool trigger2DSweepMChanEnabled = false;     // TRIGGER2DSWEEPMCHAN mode (N-channel 2D sweep)
volatile bool triggerFired = false;         // flag set by ISR, cleared by main loop
volatile bool executingWaveform = false;    // true while a triggered waveform is playing

// --- Trigger holdoff (configurable via SETHOLDOFF) ---
unsigned long triggerHoldoffUs = 50;  // holdoff after waveform completes (us)

// --- NEW: Pulse table storage ---
// Each PT entry: dwellTime (us), channel, voltage
// step is the array index (0-based internally, 1-based in the command interface)
#define MAX_PT_LENGTH 200
struct PTEntry {
  unsigned long dwellTime;  // dwell time in microseconds, minimum dwellOffset
  int channel;              // which DAC channel to set
  double voltage;           // voltage to set
};
PTEntry pulseTable[MAX_PT_LENGTH];
int ptLength = 0;  // number of active entries in pulse table

// --- NEW: Sweep storage ---
struct SweepConfig {
  bool configured;        // whether a sweep has been defined
  int channel;            // DAC channel for sweep
  double startVoltage;    // starting voltage
  double stopVoltage;     // ending voltage
  int numPoints;          // number of points in sweep
  unsigned long dwellPerPoint;  // dwell time per point in microseconds (0 = no dwell)
};
SweepConfig sweepConfig = {false, 0, 0.0, 0.0, 0, 0};

// --- NEW: 2D Sweep storage ---
struct Sweep2DConfig {
  bool configured;
  int innerChannel;           // inner (fast) sweep channel
  double innerStartV;         // inner start voltage
  double innerStopV;          // inner stop voltage
  int innerPoints;            // inner number of points
  unsigned long innerDwell;   // inner dwell per point (us)
  int outerChannel;           // outer (slow) sweep channel
  double outerStartV;         // outer start voltage
  double outerStopV;          // outer stop voltage
  int outerPoints;            // outer number of points
  unsigned long outerDwell;   // outer dwell per point (us)
};
Sweep2DConfig sweep2DConfig = {false, 0, 0.0, 0.0, 0, 0, 0, 0.0, 0.0, 0, 0};

// --- NEW: Pulse spectroscopy (PULSESPEC) ---
const char *pulseSpecCommandToken = "PULSESPEC";             // enable/disable pulse spec mode
const char *pulseSpecParamsCommandToken = "PULSESPECPARAMS";  // set pulse spec parameters

bool pulseSpecEnabled = false;  // continuous square wave mode

struct PulseSpecConfig {
  int channel;            // DAC channel for square wave
  double delta1;          // voltage subtracted from base during LOW phase
  double delta2;          // voltage added to base during HIGH phase
  double duty;            // duty cycle (0.0 to 1.0), fraction of dwell spent HIGH
  unsigned long dwell;    // total period per cycle in microseconds
};
PulseSpecConfig pulseSpecConfig = {0, 0.0, 0.0, 0.5, 1000};

// --- NEW: Synchronized multi-channel pulse spectroscopy (SYNCPULSESPEC) ---
const char *syncPulseSpecCommandToken = "SYNCPULSESPEC";           // enable/disable
const char *syncPulseSpecParamsCommandToken = "SYNCPULSESPECPARAMS"; // per-channel deltas
const char *pulseSpecParamsAllCommandToken = "PULSESPECPARAMSALL";   // shared duty & dwell
const char *resetPulseSpecCommandToken = "RESETPULSESPEC";          // reset all pulse spec

bool syncPulseSpecEnabled = false;  // synchronized all-channel pulse spec mode

// Per-channel delta storage for SYNCPULSESPEC (24 channels)
struct SyncPulseSpecDelta {
  double delta1;  // voltage subtracted during LOW phase
  double delta2;  // voltage added during HIGH phase
};
SyncPulseSpecDelta syncPulseSpecDeltas[24] = {}; // all default to {0.0, 0.0}

// Channels SYNCPULSESPEC loaded on its previous cycle (bit ch-1). A channel whose
// deltas are set back to 0,0 while the mode is running is loaded once more (at its
// base voltage) on the next cycle and then dropped, so it never stays parked at a
// pulse level.
unsigned long syncPulseSpecPrevMask = 0;

// --- SYNCPULSESPEC precomputed levels ---
// The LOW and HIGH DAC words of every channel are worked out once and reused on every
// cycle, so a cycle is just SPI writes (the same work per channel as a pulse-table step,
// which is why both use the same dwell calibration). They are worked out again on the
// first cycle after anything that could change them: any serial command, or any change
// of a tracked voltage. That one cycle is longer by the time of the calculation.
volatile bool syncPulseSpecDirty = true;
unsigned long syncPSActiveMask = 0;      // bit ch-1 set: channel has a nonzero delta
long int syncPSLowValue[25];             // DAC register word for the LOW phase  (base - delta1)
long int syncPSHighValue[25];            // DAC register word for the HIGH phase (base + delta2)
unsigned long syncPSLowTime = 0, syncPSHighTime = 0;   // phase times in us
int syncPSMarker[4] = {0, 0, 0, 0};      // marker levels to hold (see holdMarkers in the .ino)

// Shared duty and dwell for SYNCPULSESPEC
double syncPulseSpecDuty = 0.5;
unsigned long syncPulseSpecDwell = 1000;

// --- NEW: Triggered multi-channel pulse table ---
const char *triggeredPTMCCommandToken = "TRIGGEREDPTMULTICHAN";  // enable/disable
const char *setptmcCommandToken = "SETPTMC";      // set pulse table entry
const char *getptmcCommandToken = "GETPTMC";      // get pulse table entry
const char *zeroptmcCommandToken = "ZEROPTMC";    // zero pulse table
const char *mcptstepsCommandToken = "MCPTSTEPS";  // set number of time steps

volatile bool triggeredPTMultiChanEnabled = false;

// --- First-step preload for the triggered modes --------------------------------------
// While a triggered mode is armed and idle, its FIRST output update is already written to
// the DAC input registers ("staged"). A trigger then only has to pulse LDAC, which the
// trigger interrupt does itself, so the first step appears a few microseconds after the
// trigger instead of after the time it takes to convert and load it. This applies to
// TRIGGERSWEEP, TRIGGER2DSWEEP, TRIGGERPT, TRIGGEREDPTMULTICHAN, TRIGGERVIRTUALSWEEP,
// TRIGGERVIRTUAL2DSWEEP, TRIGGERSWEEPMCHAN and TRIGGER2DSWEEPMCHAN.
//
// A staged value goes to the output on the NEXT LDAC pulse, whoever sends it. So nothing
// else may pulse LDAC while values are staged: before any serial command is executed the
// staged registers are written back to the value that is on the output (preloadCancel),
// and the main loop stages again afterwards. Changing mode, SETVOLT, MCHAN, table edits
// etc. therefore always start from clean registers.
//
// To know "the value that is on the output", every write to a DAC register is remembered
// in dacShadow[]. Whenever nothing is staged, dacShadow[ch] is what channel ch outputs.
const char *preloadCommandToken = "PRELOAD";   // PRELOAD 0/1 - switch the first-step preload off/on
bool preloadEnabled = true;                    // PRELOAD 1 (default)
volatile bool preloadArmed = false;            // the first update is staged and the trigger interrupt may latch it
volatile bool preloadFired = false;            // the trigger interrupt has latched it; playback continues from there
bool preloadStaged = false;                    // some input registers hold a staged (not yet output) value (main loop only)
bool preloadRetryBlocked = false;              // staging was not possible; do not try again until something changes
unsigned long preloadMask = 0;                 // which channels are staged (bit ch-1)
unsigned long preloadRestore[25];              // what each staged channel outputs (written back by preloadCancel)
volatile bool preloadPulse = false;            // the first update includes an LDAC pulse (false: it is only a marker write)
volatile uint8_t preloadMarkerMask = 0;        // which marker pins the first update writes (bit 0 = marker 1)
volatile uint8_t preloadMarker[4] = {0, 0, 0, 0};
int preloadTrackN = 0;                         // tracked voltages the first update sets (applied when it has been latched)
uint8_t preloadTrackCh[48];
double preloadTrackV[48];
long int mcPTBaseCode[25];                     // multi-channel pulse table: base code of each table channel, worked out when staging
unsigned long dacShadow[25];                   // last word written to each channel's DAC register
unsigned long dacShadowValid = 0;              // bit ch-1 set once the channel has been written since power-up
bool preloadConsume();            // implemented in the .ino file
void preloadApplyTracking();
void preloadCancel();
void preloadFirstStep();
bool preloadWanted();
void trackDACvoltage(int channel, double voltage);

// --- Legacy RAMP dwell underflow guard ---
#define LEGACY_RAMP_DWELL_OFFSET 50

// --- Virtual sweep dwell offset ---
unsigned long virtualDwellOffset = 100;  // accounts for 2x setDACvoltage SPI overhead

// --- Virtual sweep command tokens ---
const char *triggerVirtualSweepCommandToken = "TRIGGERVIRTUALSWEEP";
const char *triggerVirtual2DSweepCommandToken = "TRIGGERVIRTUAL2DSWEEP";
const char *setVirtualSweepCommandToken = "SETVIRTUALSWEEP";
const char *setVirtual2DSweepCommandToken = "SETVIRTUAL2DSWEEP";
const char *setVirtualDwellOffsetCommandToken = "SETVIRTUALDWELLOFFSET";
const char *setHoldoffCommandToken = "SETHOLDOFF";

// --- Virtual sweep config structs ---
struct VirtualSweepConfig {
  bool configured;
  int channel1;
  double startV1, stopV1;
  int channel2;
  double startV2, stopV2;
  int numPoints;
  unsigned long dwellPerPoint;
};
VirtualSweepConfig virtualSweepConfig = {false, 0, 0.0, 0.0, 0, 0.0, 0.0, 0, 0};

struct Virtual2DSweepConfig {
  bool configured;
  int innerCh1;
  double innerStartV1, innerStopV1;
  int innerCh2;
  double innerStartV2, innerStopV2;
  int innerPoints;
  unsigned long innerDwell;
  int outerCh1;
  double outerStartV1, outerStopV1;
  int outerCh2;
  double outerStartV2, outerStopV2;
  int outerPoints;
  unsigned long outerDwell;
};
Virtual2DSweepConfig virtual2DSweepConfig = {false, 0, 0.0, 0.0, 0, 0.0, 0.0, 0, 0,
                                              0, 0.0, 0.0, 0, 0.0, 0.0, 0, 0};

// --- Function prototypes for virtual sweep execute functions (defined in .ino) ---
void executeVirtualSweep();
void executeVirtual2DSweep();


/*************************************************************************************************************
    getCommandLineFromSerialPort()
      Return the string of the next command. Commands are delimited by return"
      Handle BackSpace character
      Make all chars lowercase
*************************************************************************************************************/

bool getCommandLineFromSerialPort(char * commandLine)
{
  static uint16_t charsRead = 0;                     //uint16_t: COMMAND_BUFFER_LENGTH is now larger than 255
  static bool lineOverflow = false;                  //true once the current line has exceeded the buffer
  //read asynchronously until full command input
  while (SerialUSB.available()) {
    char c = SerialUSB.read();
    switch (c) {
      case CR:      //likely have full command in buffer now, commands are terminated by CR and/or LS
      case LF:
        commandLine[charsRead] = NULLCHAR;       //null terminate our command char array
        if (lineOverflow) {
          // The line did not fit. Executing the part that did fit could set a
          // truncated (wrong) voltage, so drop the whole line and say so.
          lineOverflow = false;
          charsRead = 0;
          commandLine[0] = NULLCHAR;
          SerialUSB.println("Error: command too long, ignored");
          break;
        }
        if (charsRead > 0)  {
          charsRead = 0;                           //charsRead is static, so have to reset
          //Serial.println(commandLine);
          return true;
        }
        break;
      default:
        // c = tolower(c);
        if (charsRead < COMMAND_BUFFER_LENGTH) {
          commandLine[charsRead++] = c;
        } else {
          lineOverflow = true;
        }
        commandLine[charsRead] = NULLCHAR;     //just in case
        break;
    }
  }
  return false;
}


/* ****************************
   readNumber: return a 16bit (for Arduino Uno) signed integer from the command line
   readWord: get a text word from the command line

*/
int readNumber () {
  char * numTextPtr = strtok(NULL, delimiters);         //K&R string.h  pg. 250
  if (numTextPtr == NULL) return 0;                     // missing argument: avoid atoi(NULL) HardFault
  return atoi(numTextPtr);                              //K&R string.h  pg. 251
}

double readFloat () {
  char * numTextPtr = strtok(NULL, delimiters);         //K&R string.h  pg. 250
  if (numTextPtr == NULL) return 0.0;                   // missing argument: avoid atof(NULL) HardFault
  double v = atof(numTextPtr);                          //K&R string.h  pg. 251
  // atof() accepts the words "nan" and "inf". A NaN voltage passes every range
  // check (all comparisons with NaN are false) and used to end up as DAC code 0,
  // i.e. the negative rail. DoMyCommand() now rejects any command line that
  // contains such a value before it gets here (see hasNonFiniteArgument); the
  // lines below are only a second line of defence.
  if (v != v) return 0.0;
  if (v > 1.0e9) v = 1.0e9;
  if (v < -1.0e9) v = -1.0e9;
  return v;
}

char * readWord() {
  char * word = strtok(NULL, delimiters);               //K&R string.h  pg. 250
  return word;
}

// ============================================================================
// --- MCHAN: set several channels at the same instant ---
//   MCHAN ch1,v1,ch2,v2,...        (1 to 24 channel,voltage pairs)
//   mchan(ch1, v1, ch2, v2, ...)   (same thing; name is case-insensitive, the
//                                   parentheses and any extra spaces are ignored)
// Every listed channel is loaded over SPI (staged), then ONE LDAC pulse updates
// them all together. The pairs may be given in any order with the same result.
// The whole line is checked before anything is written: if any channel or
// voltage is bad, nothing changes and an error is printed.
// Like SETVOLT it updates the tracked (VOLT?) voltage of each channel, clamps to
// +/-9.99 V and works in any mode. It does not change the CH selection.
// ============================================================================
const char *mchanDelimiters = ", \t\r\n:()";

// True if the line starts with the given command name (any letter case) followed by
// the end of the line, a delimiter or '('. *args is set to the text after the name.
// name must be given in upper case.
bool matchCommandName(char * commandLine, const char * name, char ** args) {
  char * p = commandLine;
  while (*p == ' ' || *p == '\t') p++;
  int len = strlen(name);
  for (int i = 0; i < len; i++) {
    char c = p[i];
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if (c != name[i]) return false;
  }
  char next = p[len];
  if (next != NULLCHAR && next != ';' && strchr(mchanDelimiters, next) == NULL) return false;  // e.g. MCHANX
  *args = p + len;
  return true;
}

void mchancmd(char * args) {
  int    channels[24];
  double voltages[24];
  bool   used[25];
  for (int i = 0; i <= 24; i++) used[i] = false;
  int numPairs = 0;

  char * tok = strtok(args, mchanDelimiters);
  while (tok != NULL) {
    // --- channel: must be a whole number 1-24, not listed twice ---
    char * endPtr;
    long ch = strtol(tok, &endPtr, 10);
    if (endPtr == tok || *endPtr != NULLCHAR || ch < 1 || ch > 24) {
      SerialUSB.print("Error: MCHAN channel must be a whole number 1-24, got '");
      SerialUSB.print(tok); SerialUSB.println("'. Nothing changed.");
      return;
    }
    if (used[ch]) {
      SerialUSB.print("Error: MCHAN channel "); SerialUSB.print((int)ch);
      SerialUSB.println(" listed more than once. Nothing changed.");
      return;
    }
    // --- voltage: must be a complete, finite number (any number of digits) ---
    tok = strtok(NULL, mchanDelimiters);
    if (tok == NULL) {
      SerialUSB.print("Error: MCHAN channel "); SerialUSB.print((int)ch);
      SerialUSB.println(" has no voltage. Nothing changed.");
      return;
    }
    double v = strtod(tok, &endPtr);
    if (endPtr == tok || *endPtr != NULLCHAR || v != v || v > 1.0e30 || v < -1.0e30) {
      SerialUSB.print("Error: MCHAN voltage for channel "); SerialUSB.print((int)ch);
      SerialUSB.print(" is not a number, got '"); SerialUSB.print(tok);
      SerialUSB.println("'. Nothing changed.");
      return;
    }
    used[ch] = true;
    channels[numPairs] = (int)ch;
    voltages[numPairs] = v;
    numPairs++;            // cannot exceed 24: channels are 1-24 and may not repeat
    tok = strtok(NULL, mchanDelimiters);
  }

  if (numPairs == 0) {
    SerialUSB.println("Error: MCHAN needs channel,voltage pairs, e.g. MCHAN 1,1.23,3,4.1. Nothing changed.");
    return;
  }

  // Everything checked: stage every channel, then update them all with one LDAC pulse.
  ldacIdle();
  for (int i = 0; i < numPairs; i++) {
    loadDACvoltage(channels[i], voltages[i]);
  }
  ldacPulse();

  if (verbosestatus == 1) {
    SerialUSB.print("MCHAN: "); SerialUSB.print(numPairs);
    SerialUSB.println(" channel(s) updated together");
  }
}

// ============================================================================
// --- Multi-channel triggered sweeps: SETSWEEPMCHAN / SET2DSWEEPMCHAN ---
//
// One "sweep group" is any number of channels that step together, plus a point
// count and a dwell:
//
//     ch1,start1,stop1, ch2,start2,stop2, ... , points, dwell
//     \______________ one triple per channel ___/  \_ always the last two _/
//
// At point i (0 .. points-1) every channel k of the group is set to
//     V_k(i) = start_k + (stop_k - start_k) * i / (points - 1)
// (the last point is exactly stop_k). All channels of the group are loaded and
// then updated together with ONE LDAC pulse, followed by the dwell (us).
//
//   SETSWEEPMCHAN <group>
//       1D sweep of one group. Enable with TRIGGERSWEEPMCHAN 1, fire with a
//       hardware trigger or *TRG. Afterwards every channel returns to its start
//       voltage (one LDAC update).
//
//   SET2DSWEEPMCHAN <inner group> ; <outer group>
//       2D raster. The group BEFORE the semicolon is the inner (fast) loop, the
//       group AFTER it is the outer (slow) loop - the same inner-then-outer order
//       as SET2DSWEEP and SETVIRTUAL2DSWEEP. For each outer point: set the outer
//       channels (one LDAC update), wait outer dwell, run the whole inner sweep,
//       then put the inner channels back to their start (one LDAC update). On the
//       first outer point the inner channels are set to their start together with
//       the outer channels, so the raster always begins from a defined corner.
//       Enable with TRIGGER2DSWEEPMCHAN 1. Afterwards all channels of both groups
//       return to their start voltages in one LDAC update.
//
// Format rules (same as MCHAN): command name in any letter case; commas and/or
// spaces between values; parentheses, tabs and extra spaces are ignored; voltages
// may have any number of digits. A channel may appear only once per command (not
// in both groups either). points is a whole number 2-16383, dwell a whole number
// of microseconds 0-1000000. The whole line is checked first: on any error an
// "Error: ..." line is printed and the previous configuration is kept.
// ============================================================================
#define MCHAN_SWEEP_MAX_POINTS 16383
#define MCHAN_SWEEP_MAX_DWELL  1000000UL

struct MChanSweepGroup {
  int numCh;
  int ch[24];
  double startV[24];
  double stopV[24];
  int points;
  unsigned long dwell;   // us
  // --- filled in by prepareMChanSweepGroup() when the sweep is configured ---
  // Each point is found by adding a fixed step to a running value (32.32 fixed-point DAC
  // code), so a point costs one 64-bit add per channel instead of floating-point math.
  long long accStart[24];   // exact (unrounded) DAC code of the start voltage, 32 fractional bits
  long long accStep[24];    // exact DAC code change per point, 32 fractional bits
  long int minCode[24];     // DAC codes of the -9.99 V and +9.99 V clamps for that channel
  long int maxCode[24];
  long int startValue[24];  // DAC register word of the start voltage (identical to SETVOLT)
  long int stopValue[24];   // DAC register word of the stop voltage  (identical to SETVOLT)
};
struct SweepMChanConfig   { bool configured; MChanSweepGroup group; };
struct Sweep2DMChanConfig { bool configured; MChanSweepGroup inner; MChanSweepGroup outer; };
SweepMChanConfig   sweepMChanConfig;     // globals are zero-initialised: configured = false
Sweep2DMChanConfig sweep2DMChanConfig;

// Strict number parsing: the whole token must be a number.
bool parseWholeNumber(const char * tok, long * out) {
  char * endPtr;
  long v = strtol(tok, &endPtr, 10);
  if (endPtr == tok || *endPtr != NULLCHAR) return false;
  *out = v;
  return true;
}
bool parseVoltage(const char * tok, double * out) {
  char * endPtr;
  double v = strtod(tok, &endPtr);
  if (endPtr == tok || *endPtr != NULLCHAR || v != v || v > 1.0e30 || v < -1.0e30) return false;
  *out = v;
  return true;
}

void mchanSweepError(const char * cmd, const char * label, const char * what, const char * tok) {
  SerialUSB.print("Error: "); SerialUSB.print(cmd); SerialUSB.print(label); SerialUSB.print(what);
  if (tok != NULL) { SerialUSB.print(", got '"); SerialUSB.print(tok); SerialUSB.print("'"); }
  SerialUSB.println(". Nothing changed.");
}

// Parses "ch,start,stop, ch,start,stop, ..., points, dwell" into *out.
// used[] (index 1-24) records channels already taken by this command, so a channel
// cannot be listed twice or appear in both groups of a 2D sweep.
// label is "" for the 1D sweep, " inner group" / " outer group" for the 2D sweep.
bool parseMChanSweepGroup(char * text, MChanSweepGroup * out, bool * used, const char * cmd, const char * label) {
  const int MAX_TOKENS = 24 * 3 + 2;
  char * tokens[MAX_TOKENS];
  int numTokens = 0;
  char * tok = strtok(text, mchanDelimiters);
  while (tok != NULL) {
    if (numTokens >= MAX_TOKENS) { mchanSweepError(cmd, label, " has too many values", NULL); return false; }
    tokens[numTokens++] = tok;
    tok = strtok(NULL, mchanDelimiters);
  }
  if (numTokens < 5 || (numTokens - 2) % 3 != 0) {
    mchanSweepError(cmd, label, " needs ch,start,stop for each channel, then points,dwell", NULL);
    return false;
  }
  int numCh = (numTokens - 2) / 3;
  for (int k = 0; k < numCh; k++) {
    long ch;
    if (!parseWholeNumber(tokens[3 * k], &ch) || ch < 1 || ch > 24) {
      mchanSweepError(cmd, label, " channel must be a whole number 1-24", tokens[3 * k]); return false;
    }
    if (used[ch]) { mchanSweepError(cmd, label, " channel listed more than once", tokens[3 * k]); return false; }
    used[ch] = true;
    if (!parseVoltage(tokens[3 * k + 1], &out->startV[k])) { mchanSweepError(cmd, label, " start voltage is not a number", tokens[3 * k + 1]); return false; }
    if (!parseVoltage(tokens[3 * k + 2], &out->stopV[k]))  { mchanSweepError(cmd, label, " stop voltage is not a number", tokens[3 * k + 2]); return false; }
    out->ch[k] = (int)ch;
  }
  long points, dwell;
  if (!parseWholeNumber(tokens[numTokens - 2], &points) || points < 2 || points > MCHAN_SWEEP_MAX_POINTS) {
    mchanSweepError(cmd, label, " points must be a whole number 2-16383", tokens[numTokens - 2]); return false;
  }
  if (!parseWholeNumber(tokens[numTokens - 1], &dwell) || dwell < 0 || dwell > (long)MCHAN_SWEEP_MAX_DWELL) {
    mchanSweepError(cmd, label, " dwell must be a whole number of microseconds 0-1000000", tokens[numTokens - 1]); return false;
  }
  out->numCh = numCh;
  out->points = (int)points;
  out->dwell = (unsigned long)dwell;
  return true;
}

void printMChanSweepGroup(const char * title, MChanSweepGroup * g) {
  SerialUSB.println(title);
  for (int k = 0; k < g->numCh; k++) {
    SerialUSB.print("  ch"); SerialUSB.print(g->ch[k]);
    SerialUSB.print(": "); SerialUSB.print(g->startV[k], 6);
    SerialUSB.print(" -> "); SerialUSB.println(g->stopV[k], 6);
  }
  print2("  points=", g->points);
  print2("  dwell(us)=", (int)g->dwell);
}

// SETSWEEPMCHAN ch1,start1,stop1, ch2,start2,stop2, ..., points, dwell
void setsweepmchancmd(char * args) {
  bool used[25];
  for (int i = 0; i <= 24; i++) used[i] = false;
  MChanSweepGroup g;
  if (!parseMChanSweepGroup(args, &g, used, "SETSWEEPMCHAN", "")) return;   // previous config kept
  sweepMChanConfig.group = g;
  prepareMChanSweepGroup(&sweepMChanConfig.group);
  sweepMChanConfig.configured = true;
  if (verbosestatus == 1) printMChanSweepGroup("Multi-channel sweep configured:", &sweepMChanConfig.group);
}

// SET2DSWEEPMCHAN <inner group> ; <outer group>
void set2dsweepmchancmd(char * args) {
  // split at the semicolon: exactly one is required
  char * semi = strchr(args, ';');
  if (semi == NULL || strchr(semi + 1, ';') != NULL) {
    mchanSweepError("SET2DSWEEPMCHAN", "", " needs exactly one ';' between the inner and outer groups", NULL);
    return;
  }
  *semi = NULLCHAR;
  bool used[25];
  for (int i = 0; i <= 24; i++) used[i] = false;
  MChanSweepGroup inner, outer;
  if (!parseMChanSweepGroup(args, &inner, used, "SET2DSWEEPMCHAN", " inner group")) return;      // previous config kept
  if (!parseMChanSweepGroup(semi + 1, &outer, used, "SET2DSWEEPMCHAN", " outer group")) return;  // previous config kept
  sweep2DMChanConfig.inner = inner;
  sweep2DMChanConfig.outer = outer;
  prepareMChanSweepGroup(&sweep2DMChanConfig.inner);
  prepareMChanSweepGroup(&sweep2DMChanConfig.outer);
  sweep2DMChanConfig.configured = true;
  if (verbosestatus == 1) {
    printMChanSweepGroup("Multi-channel 2D sweep configured. Inner (fast) group:", &sweep2DMChanConfig.inner);
    printMChanSweepGroup("Outer (slow) group:", &sweep2DMChanConfig.outer);
  }
}

// Shared enable/disable for the two modes (same pattern as TRIGGERVIRTUALSWEEP).
void setMChanSweepMode(char * args, bool is2D) {
  char * tok = strtok(args, mchanDelimiters);
  int val = (tok == NULL) ? 0 : atoi(tok);
  const char * name = is2D ? "TRIGGER2DSWEEPMCHAN" : "TRIGGERSWEEPMCHAN";
  if (val == 1) {
    if (is2D ? !sweep2DMChanConfig.configured : !sweepMChanConfig.configured) {
      SerialUSB.print("Error: configure the sweep first with ");
      SerialUSB.println(is2D ? "SET2DSWEEPMCHAN" : "SETSWEEPMCHAN");
      return;
    }
    noInterrupts();
    triggerSweepMChanEnabled = !is2D;
    trigger2DSweepMChanEnabled = is2D;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) { SerialUSB.print(name); SerialUSB.println(" mode ENABLED (all other modes disabled)"); }
  } else {
    noInterrupts();
    if (is2D) trigger2DSweepMChanEnabled = false; else triggerSweepMChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) { SerialUSB.print(name); SerialUSB.println(" mode DISABLED"); }
  }
}
void triggersweepmchancmd(char * args)   { setMChanSweepMode(args, false); }
void trigger2dsweepmchancmd(char * args) { setMChanSweepMode(args, true); }

// PRELOAD 0/1 - first-step preload for the triggered modes (see the block comment at
// preloadArmed). The staged registers were already written back before this command was
// dispatched, so switching it off leaves nothing staged.
void preloadcmd() {
  char *tok = strtok(NULL, delimiters);
  long v;
  if (tok == NULL || !parseWholeNumber(tok, &v) || (v != 0 && v != 1) || strtok(NULL, delimiters) != NULL) {
    SerialUSB.println("Error: PRELOAD needs 0 or 1. Nothing changed.");
    return;
  }
  preloadEnabled = (v == 1);
  if (verbosestatus) {
    SerialUSB.print("First-step preload "); SerialUSB.println(preloadEnabled ? "ON" : "OFF");
  }
}

// SETSYNCDWELLOFFSET one,all - calibration of the dwell offset for LDAC-synchronized
// updates: the overhead (us) of an update that loads 1 channel and of one that loads
// all 24. Offsets for 2..23 channels are interpolated. Both values are required.
int setsyncdwelloffsetcmd() {
  char * t1 = strtok(NULL, delimiters);
  char * t2 = strtok(NULL, delimiters);
  long one, all;
  if (t1 == NULL || t2 == NULL || !parseWholeNumber(t1, &one) || !parseWholeNumber(t2, &all) ||
      one < 0 || all < 0 || one > 1000000L || all > 1000000L) {
    SerialUSB.println("Error: SETSYNCDWELLOFFSET needs two whole numbers of microseconds (1-channel offset, 24-channel offset), 0-1000000. Nothing changed.");
    return -1;
  }
  oneChannelSyncDwellOffset = (unsigned long)one;
  allChannelDwellOffset = (unsigned long)all;
  rebuildSyncDwellLUT();
  if (verbosestatus == 1) {
    SerialUSB.print("Sync dwell offset: 1 ch = "); SerialUSB.print(oneChannelSyncDwellOffset);
    SerialUSB.print(" us, 24 ch = "); SerialUSB.print(allChannelDwellOffset);
    SerialUSB.print(" us, e.g. 3 ch = "); SerialUSB.print(syncDwellOffsetLUT[3]); SerialUSB.println(" us");
  }
  return 0;
}

// ============================================================================
// --- TESTTIMING1 ... TESTTIMING24, TESTTIMINGALL: measure the update overhead ---
//
//   TESTTIMING<n> [dwell_us] [cycles] [amplitude_V] [first_channel]
//   TESTTIMINGALL [dwell_us] [cycles] [amplitude_V]
//
// Runs a square wave on n channels at once (first_channel .. first_channel+n-1)
// THROUGH THE MULTI-CHANNEL PULSE TABLE CODE, so what is measured is exactly what
// a real table costs: every step loads n channels, pulses LDAC, writes the four
// markers and dwells. It starts immediately (no trigger needed) and prints the
// average time per step as timed by the MCU.
//
//   dwell_us    0 (default): no dwell at all, so the time per step IS the overhead
//               of an n-channel update. TESTTIMING1 gives the "one" value and
//               TESTTIMINGALL the "all" value for SETSYNCDWELLOFFSET; 2, 3, 4 show
//               the slope and the intercept (fixed overhead).
//               > 0: the step uses the normal dwell compensation; once calibrated
//               the time per step should equal dwell_us.
//   cycles      number of square-wave periods, 1-250 (default 100 = 200 steps)
//   amplitude_V size of the step added to each channel's present voltage; nonzero,
//               at most +/-1 V (default 0.05 V). Channels return to their present
//               voltage afterwards; tracked voltages are not changed.
//   On a scope the half-period of the square wave on any test channel is the
//   time per step.
//
// NOTE: these commands use the multi-channel pulse table as scratch space and
// leave it cleared (as after ZEROPTMC). Marker outputs are held at their current
// levels during the test.
// ============================================================================
void testtimingcmd(const char * suffix) {
  long numCh;
  bool all = (strcmp(suffix, "ALL") == 0);
  if (all) numCh = 24;
  else if (!parseWholeNumber(suffix, &numCh) || numCh < 1 || numCh > 24) {
    SerialUSB.println("Error: use TESTTIMING1 ... TESTTIMING24 or TESTTIMINGALL. Nothing changed.");
    return;
  }
  long dwell = 0, cycles = 100, firstCh = 1;
  double amplitude = 0.05;
  char * tok;
  if ((tok = strtok(NULL, delimiters)) != NULL) {
    if (!parseWholeNumber(tok, &dwell) || dwell < 0 || dwell > 1000000L) {
      SerialUSB.println("Error: TESTTIMING dwell must be a whole number of microseconds 0-1000000. Nothing changed."); return;
    }
    if ((tok = strtok(NULL, delimiters)) != NULL) {
      if (!parseWholeNumber(tok, &cycles) || cycles < 1 || cycles > MC_PT_MAX_STEPS / 2) {
        SerialUSB.println("Error: TESTTIMING cycles must be a whole number 1-250. Nothing changed."); return;
      }
      if ((tok = strtok(NULL, delimiters)) != NULL) {
        if (!parseVoltage(tok, &amplitude) || amplitude == 0.0 || amplitude > 1.0 || amplitude < -1.0) {
          SerialUSB.println("Error: TESTTIMING amplitude must be a nonzero voltage between -1 and 1 V. Nothing changed."); return;
        }
        if ((tok = strtok(NULL, delimiters)) != NULL) {
          if (!parseWholeNumber(tok, &firstCh) || firstCh < 1 || firstCh + numCh - 1 > 24) {
            SerialUSB.println("Error: TESTTIMING first channel must leave all test channels within 1-24. Nothing changed."); return;
          }
        }
      }
    }
  }

  // Build the square wave in the pulse table: even steps = +amplitude, odd steps = 0.
  // Every step therefore changes (and loads) exactly numCh channels.
  int numSteps = (int)cycles * 2;
  int m1 = digitalRead(marker1pin_h), m2 = digitalRead(marker2pin_h), m3 = digitalRead(marker3pin_h), m4 = digitalRead(marker4pin_h);
  zeroptmcSilent();
  mcPTNumSteps = numSteps;
  for (int t = 0; t < numSteps; t++) {
    mcPulseTable[0][t] = dwell;
    mcPulseTable[25][t] = m1; mcPulseTable[26][t] = m2; mcPulseTable[27][t] = m3; mcPulseTable[28][t] = m4;  // markers stay as they are
    if (t % 2 == 0) {
      for (int ch = (int)firstCh; ch < (int)(firstCh + numCh); ch++) setMCPTvalue(ch, t, amplitude);
    }
  }
  recountMCPTActiveChannels();

  noInterrupts(); executingWaveform = true; interrupts();   // ignore hardware triggers during the test
  executeTriggeredPTMultiChan();
  unsigned long loopMicros = mcPTLastLoopMicros;
  unsigned long offsetUsed = (dwell > 0) ? syncDwellOffsetLUT[numCh] : 0;
  zeroptmcSilent();                                         // leave the table cleared
  noInterrupts(); executingWaveform = false; triggerFired = false; interrupts();

  SerialUSB.print("TESTTIMING"); SerialUSB.print(suffix);
  SerialUSB.print(": "); SerialUSB.print((int)numCh); SerialUSB.print(" ch (");
  SerialUSB.print((int)firstCh); SerialUSB.print("-"); SerialUSB.print((int)(firstCh + numCh - 1));
  SerialUSB.print("), "); SerialUSB.print(numSteps); SerialUSB.print(" steps, dwell ");
  SerialUSB.print((int)dwell); SerialUSB.print(" us, offset used "); SerialUSB.print(offsetUsed);
  SerialUSB.print(" us, loop "); SerialUSB.print(loopMicros); SerialUSB.print(" us, ");
  SerialUSB.print((double)loopMicros / (double)numSteps, 1); SerialUSB.println(" us per step. Pulse table cleared.");
}

void
nullCommand(char * ptrToCommandName) {
  print2("Command not found: ", ptrToCommandName);      //see above for macro print2
}


/****************************************************
   Add your commands here
*/

int addCommand() {                                      //Modify here
  int firstOperand = readNumber();
  int secondOperand = readNumber();
  return firstOperand + secondOperand;
}

int subtractCommand() {                                //Modify here
  int firstOperand = readNumber();
  int secondOperand = readNumber();
  return firstOperand - secondOperand;
}

int setchannel() {
  int ch = readNumber();
  if (ch < 1 || ch > 24) {
    SerialUSB.println("Error: channel must be 1-24");
    return currentchannel;
  }
  currentchannel = ch; // sets the current channel
  return currentchannel;
}

int getchannel() {
  return currentchannel;
}

int setvoltagecmd() {
  newvoltage = readFloat(); // sets the current channel
  if (currentchannel < 1 || currentchannel > 24) {
    SerialUSB.println("Error: no valid channel selected (use CH 1-24 first)");
    return 0;
  }
  setDACvoltage(currentchannel, newvoltage);
  return newvoltage;
}

int setvoltage2cmd() {
  int ch = readNumber();
  newvoltage = readFloat(); // sets the current channel
  if (ch < 1 || ch > 24) {
    SerialUSB.println("Error: channel must be 1-24");
    return 0;
  }
  currentchannel = ch;
  setDACvoltage(currentchannel, newvoltage);
  return newvoltage;
}

int testcmd() {
  setDACvoltage(1, 0.1);
  setDACvoltage(2, 0.2);
  setDACvoltage(3, 0.3);
  setDACvoltage(4, 0.4);
  setDACvoltage(5, 0.5);
  setDACvoltage(6, 0.6);
  setDACvoltage(7, 0.7);
  setDACvoltage(8, 0.8);
  setDACvoltage(9, 0.9);
  setDACvoltage(10, 1.0);
  setDACvoltage(11, 1.1);
  setDACvoltage(12, 1.2);
  setDACvoltage(13, 1.3);
  setDACvoltage(14, 1.4);
  setDACvoltage(15, 1.5);
  setDACvoltage(16, 1.6);
  setDACvoltage(17, 1.7);
  setDACvoltage(18, 1.8);
  setDACvoltage(19, 1.9);
  setDACvoltage(20, 2.0);
  setDACvoltage(21, 2.1);
  setDACvoltage(22, 2.2);
  setDACvoltage(23, 2.3);
  setDACvoltage(24, 2.4);
  return 1;
}


int vgndcmd() {
  setDACvoltage(1, 0);
  setDACvoltage(2, 0);
  setDACvoltage(3, 0);
  setDACvoltage(4, 0);
  setDACvoltage(5, 0);
  setDACvoltage(6, 0);
  setDACvoltage(7, 0);
  setDACvoltage(8, 0);
  setDACvoltage(9, 0);
  setDACvoltage(10, 0);
  setDACvoltage(11, 0);
  setDACvoltage(12, 0);
  setDACvoltage(13, 0);
  setDACvoltage(14, 0);
  setDACvoltage(15, 0);
  setDACvoltage(16, 0);
  setDACvoltage(17, 0);
  setDACvoltage(18, 0);
  setDACvoltage(19, 0);
  setDACvoltage(20, 0);
  setDACvoltage(21, 0);
  setDACvoltage(22, 0);
  setDACvoltage(23, 0);
  setDACvoltage(24, 0);
  return 1;
}

double getvoltagecmd() {
  double voltage = getDACvoltage(currentchannel);
  return voltage;
}

int verboseset() {
  verbosestatus = readNumber(); // sets the current channel
  return verbosestatus;
}

int initialize() {
  initDACS();
  return 1;
}

// [shize]
int rampcmd() {
  
  int channel = readNumber();
  double vStart = readFloat();
  double vStep = readFloat();
  int numPoints = readNumber();
  int dwellingTime = readNumber();

  triggerISRramp = {true, channel, vStart, vStep, numPoints, dwellingTime};

  // preload the first step only for ldac1 now
  // digitalWrite(22, HIGH); // set high to start loading channels
  // digitalWrite(36, HIGH);
  // digitalWrite(33, HIGH);
  // setDACvoltage(currentchannel, vStart);

  return 1;
} 

// This cmd should be called if there's missing trigger and
// ldac lines stuck at HIGH
int unarmcmd() {
  
  triggerISRramp.armed = false;

  // digitalWrite(22, LOW); // Put ldacs back down
  // digitalWrite(36, LOW);
  // digitalWrite(33, LOW);

  return 1;
} 


// ============================================================================
// --- NEW COMMAND FUNCTIONS: Triggered Sweep and Pulse Table ---
// ============================================================================

// TRIGGERSWEEP 0/1 - enable/disable triggered sweep mode
// If set to 1, disables TRIGGERPT, TRIGGER2DSWEEP, and PULSESPEC
int triggerSweepcmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    triggerSweepEnabled = true;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered sweep mode ENABLED (all other modes disabled)");
    }
  } else {
    triggerSweepEnabled = false;
    triggerFired = false;
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered sweep mode DISABLED");
    }
  }
  return val;
}

// TRIGGERPT 0/1 - enable/disable triggered pulse table mode
// If set to 1, disables TRIGGERSWEEP, TRIGGER2DSWEEP, and PULSESPEC
int triggerPTcmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    triggerPTEnabled = true;
    triggerSweepEnabled = false;
    trigger2DSweepEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered pulse table mode ENABLED (all other modes disabled)");
    }
  } else {
    triggerPTEnabled = false;
    triggerFired = false;
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered pulse table mode DISABLED");
    }
  }
  return val;
}

// PTLENGTH number - set the length (number of steps) in the pulse table
int ptLengthcmd() {
  int len = readNumber();
  if (len < 0) len = 0;
  if (len > MAX_PT_LENGTH) len = MAX_PT_LENGTH;
  ptLength = len;
  if (verbosestatus == 1) {
    print2("Pulse table length set to ", ptLength);
  }
  return ptLength;
}

// SETPT step, time, channel, voltage
// step is 1-based row index, time is dwell in microseconds (min dwellOffset),
// channel is which DAC channel (1-24) or marker (25-28, voltage 0=LOW 1=HIGH)
int setPTcmd() {
  int step = readNumber();       // 1-based
  double time_us = readFloat();  // dwell time in microseconds
  int channel = readNumber();    // DAC channel
  double voltage = readFloat();  // voltage

  int idx = step - 1;  // convert to 0-based index
  if (idx < 0 || idx >= MAX_PT_LENGTH) {
    SerialUSB.println("SETPT error: step out of range (1 to MAX_PT_LENGTH)");
    return -1;
  }
  
  // enforce minimum dwell time of dwellOffset
  if (time_us < (double)dwellOffset) time_us = (double)dwellOffset;
  
  pulseTable[idx].dwellTime = (unsigned long)time_us;
  pulseTable[idx].channel = channel;
  pulseTable[idx].voltage = voltage;

  if (verbosestatus == 1) {
    print2("SETPT step=", step);
    print2("  time(us)=", (int)time_us);
    print2("  channel=", channel);
    SerialUSB.print("  voltage=");
    SerialUSB.println(voltage, 6);
  }
  return 0;
}

// CLEARPT - clear the pulse table, setting all values to zero
int clearPTcmd() {
  for (int i = 0; i < MAX_PT_LENGTH; i++) {
    pulseTable[i].dwellTime = 0;
    pulseTable[i].channel = 0;
    pulseTable[i].voltage = 0.0;
  }
  ptLength = 0;
  if (verbosestatus == 1) {
    SerialUSB.println("Pulse table cleared");
  }
  return 0;
}

// SETSWEEP channel, startVoltage, stopVoltage, points, dwellPerPoint
// Defines a sweep to be played on trigger. dwellPerPoint default is 0 (no extra dwell).
int setSweepcmd() {
  int channel = readNumber();
  double startV = readFloat();
  double stopV = readFloat();
  int points = readNumber();
  double dwell = readFloat();  // use readFloat to allow 0 default

  if (points < 2) points = 2;  // need at least 2 points for a sweep
  if (dwell < 0) dwell = 0;

  sweepConfig.configured = true;
  sweepConfig.channel = channel;
  sweepConfig.startVoltage = startV;
  sweepConfig.stopVoltage = stopV;
  sweepConfig.numPoints = points;
  sweepConfig.dwellPerPoint = (unsigned long)dwell;

  if (verbosestatus == 1) {
    print2("Sweep configured: channel=", channel);
    SerialUSB.print("  startV="); SerialUSB.println(startV, 6);
    SerialUSB.print("  stopV="); SerialUSB.println(stopV, 6);
    print2("  points=", points);
    print2("  dwellPerPoint(us)=", (int)dwell);
  }
  return 0;
}

// *TRG - software trigger: sets the triggerFired flag just like the hardware ISR would
int softTrigcmd() {
  if (triggerSweepEnabled || triggerPTEnabled || trigger2DSweepEnabled || triggeredPTMultiChanEnabled || triggerVirtualSweepEnabled || triggerVirtual2DSweepEnabled ||
      triggerSweepMChanEnabled || trigger2DSweepMChanEnabled) {
    triggerFired = true;
    if (verbosestatus == 1) {
      SerialUSB.println("Software trigger fired");
    }
  } else {
    // Also handle the old RAMP-style trigger for backwards compatibility
    if (triggerISRramp.armed) {
      // Directly execute the old ramp ISR behavior
      for (int i = 0; i < triggerISRramp.numPoints; i++) {
        setDACvoltage(triggerISRramp.channel, triggerISRramp.vStart + i * triggerISRramp.vStep);
        if (triggerISRramp.dwellingTime > LEGACY_RAMP_DWELL_OFFSET) {
          delayMicroseconds(triggerISRramp.dwellingTime - LEGACY_RAMP_DWELL_OFFSET);
        }
      }
      if (verbosestatus == 1) {
        SerialUSB.println("Software trigger fired (legacy RAMP mode)");
      }
    } else {
      SerialUSB.println("No trigger mode enabled.");
    }
  }
  return 0;
}


// TRIGGER2DSWEEP 0/1 - enable/disable triggered 2D sweep mode
// If set to 1, disables TRIGGERSWEEP, TRIGGERPT, and PULSESPEC
int trigger2DSweepcmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    trigger2DSweepEnabled = true;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered 2D sweep mode ENABLED (all other modes disabled)");
    }
  } else {
    trigger2DSweepEnabled = false;
    triggerFired = false;
    if (verbosestatus == 1) {
      SerialUSB.println("Triggered 2D sweep mode DISABLED");
    }
  }
  return val;
}

// SET2DSWEEP ch_inner, startV_inner, stopV_inner, pts_inner, dwell_inner,
//            ch_outer, startV_outer, stopV_outer, pts_outer, dwell_outer
// Defines a 2D raster sweep. On trigger, the outer channel steps through its
// range and at each outer step the inner channel sweeps its full range.
int set2DSweepcmd() {
  int chInner = readNumber();
  double startInner = readFloat();
  double stopInner = readFloat();
  int ptsInner = readNumber();
  double dwellInner = readFloat();
  int chOuter = readNumber();
  double startOuter = readFloat();
  double stopOuter = readFloat();
  int ptsOuter = readNumber();
  double dwellOuter = readFloat();

  if (ptsInner < 2) ptsInner = 2;
  if (ptsOuter < 2) ptsOuter = 2;
  if (dwellInner < 0) dwellInner = 0;
  if (dwellOuter < 0) dwellOuter = 0;

  sweep2DConfig.configured = true;
  sweep2DConfig.innerChannel = chInner;
  sweep2DConfig.innerStartV = startInner;
  sweep2DConfig.innerStopV = stopInner;
  sweep2DConfig.innerPoints = ptsInner;
  sweep2DConfig.innerDwell = (unsigned long)dwellInner;
  sweep2DConfig.outerChannel = chOuter;
  sweep2DConfig.outerStartV = startOuter;
  sweep2DConfig.outerStopV = stopOuter;
  sweep2DConfig.outerPoints = ptsOuter;
  sweep2DConfig.outerDwell = (unsigned long)dwellOuter;

  if (verbosestatus == 1) {
    print2("2D Sweep configured: inner ch=", chInner);
    SerialUSB.print("  inner startV="); SerialUSB.println(startInner, 6);
    SerialUSB.print("  inner stopV="); SerialUSB.println(stopInner, 6);
    print2("  inner points=", ptsInner);
    print2("  inner dwell(us)=", (int)dwellInner);
    print2("  outer ch=", chOuter);
    SerialUSB.print("  outer startV="); SerialUSB.println(startOuter, 6);
    SerialUSB.print("  outer stopV="); SerialUSB.println(stopOuter, 6);
    print2("  outer points=", ptsOuter);
    print2("  outer dwell(us)=", (int)dwellOuter);
  }
  return 0;
}

// SETDWELLOFFSET value - set the programmable dwell offset in microseconds
// This is the minimum overhead subtracted from all dwell times.
int setDwellOffsetcmd() {
  int val = readNumber();
  if (val < 0) val = 0;
  dwellOffset = (unsigned long)val;
  if (verbosestatus == 1) {
    print2("Dwell offset set to (us): ", val);
  }
  return val;
}

// PULSESPEC 0/1 - enable/disable continuous pulse spectroscopy mode
// If set to 1, disables TRIGGERSWEEP, TRIGGERPT, and TRIGGER2DSWEEP.
// When disabled, restores the pulseSpec channel to its original base voltage.
int pulseSpeccmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    pulseSpecEnabled = true;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    syncPulseSpecEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("PULSESPEC mode ENABLED (all other modes disabled)");
      print2("  channel=", pulseSpecConfig.channel);
      SerialUSB.print("  delta1="); SerialUSB.println(pulseSpecConfig.delta1, 6);
      SerialUSB.print("  delta2="); SerialUSB.println(pulseSpecConfig.delta2, 6);
      SerialUSB.print("  duty="); SerialUSB.println(pulseSpecConfig.duty, 4);
      print2("  dwell(us)=", (int)pulseSpecConfig.dwell);
    }
  } else {
    if (pulseSpecEnabled) {
      // Restore the channel to its original base voltage before disabling
      double baseV = getDACvoltage(pulseSpecConfig.channel);
      pulseSpecEnabled = false;  // disable FIRST so setDACvoltage updates tracking var
      setDACvoltage(pulseSpecConfig.channel, baseV);
      if (verbosestatus == 1) {
        SerialUSB.print("PULSESPEC mode DISABLED, channel ");
        SerialUSB.print(pulseSpecConfig.channel);
        SerialUSB.print(" restored to ");
        SerialUSB.println(baseV, 6);
      }
    } else {
      pulseSpecEnabled = false;
      if (verbosestatus == 1) {
        SerialUSB.println("PULSESPEC mode DISABLED");
      }
    }
  }
  return val;
}

// PULSESPECPARAMS channel, delta_1, delta_2, duty, dwell
// Configure the pulse spectroscopy square wave parameters.
// delta_1: voltage subtracted from base during LOW phase
// delta_2: voltage added to base during HIGH phase
// duty: fraction of total dwell spent in HIGH phase (0.0 to 1.0)
// dwell: total cycle period in microseconds
int pulseSpecParamscmd() {
  int channel = readNumber();
  double delta1 = readFloat();
  double delta2 = readFloat();
  double duty = readFloat();
  double dwell = readFloat();

  // Clamp duty cycle to 0.0 - 1.0
  if (duty < 0.0) duty = 0.0;
  if (duty > 1.0) duty = 1.0;

  // Clamp dwell to non-negative
  if (dwell < 0.0) dwell = 0.0;

  pulseSpecConfig.channel = channel;
  pulseSpecConfig.delta1 = delta1;
  pulseSpecConfig.delta2 = delta2;
  pulseSpecConfig.duty = duty;
  pulseSpecConfig.dwell = (unsigned long)dwell;

  if (verbosestatus == 1) {
    print2("PULSESPEC params: channel=", channel);
    SerialUSB.print("  delta1="); SerialUSB.println(delta1, 6);
    SerialUSB.print("  delta2="); SerialUSB.println(delta2, 6);
    SerialUSB.print("  duty="); SerialUSB.println(duty, 4);
    print2("  dwell(us)=", (int)dwell);
  }
  return 0;
}

// SYNCPULSESPEC 0/1 - enable/disable synchronized multi-channel pulse spectroscopy
// Uses LDAC to update all 24 channels simultaneously.
// If set to 1, disables all other modes.
// When disabled, restores all channels to their base voltages.
int syncPulseSpeccmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    syncPulseSpecEnabled = true;
    pulseSpecEnabled = false;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    interrupts();
    // SYNCPULSESPEC now only loads the channels that have a nonzero delta. The old
    // firmware re-loaded all 24 channels with their tracked (SETVOLT) voltage on
    // every phase, which also pulled back any channel left off its tracked voltage
    // (e.g. by switching here straight from PULSESPEC). Do that once here, in a
    // single LDAC update, for the channels that will NOT be pulsed, so the starting
    // state is the same. The pulsed channels go straight to their LOW-phase value
    // on the first cycle, exactly as before.
    unsigned long notPulsedMask = 0;
    for (int ch = 1; ch <= 24; ch++) {
      if (syncPulseSpecDeltas[ch - 1].delta1 == 0.0 && syncPulseSpecDeltas[ch - 1].delta2 == 0.0) {
        notPulsedMask |= (1UL << (ch - 1));
      }
    }
    reloadBaseVoltages(notPulsedMask);
    syncPulseSpecPrevMask = 0;
    if (verbosestatus == 1) {
      SerialUSB.println("SYNCPULSESPEC mode ENABLED (all other modes disabled)");
      SerialUSB.print("  duty="); SerialUSB.println(syncPulseSpecDuty, 4);
      print2("  dwell(us)=", (int)syncPulseSpecDwell);
    }
  } else {
    if (syncPulseSpecEnabled) {
      syncPulseSpecEnabled = false;  // disable FIRST so setDACvoltage updates tracking
      // Restore all channels to their base voltages
      for (int ch = 1; ch <= 24; ch++) {
        double baseV = getDACvoltage(ch);
        setDACvoltage(ch, baseV);
      }
      // Leave LDAC in its idle (HIGH) state
      ldacIdle();
      if (verbosestatus == 1) {
        SerialUSB.println("SYNCPULSESPEC mode DISABLED, all channels restored");
      }
    } else {
      syncPulseSpecEnabled = false;
      if (verbosestatus == 1) {
        SerialUSB.println("SYNCPULSESPEC mode DISABLED");
      }
    }
  }
  return val;
}

// SYNCPULSESPECPARAMS channel, delta_1, delta_2
// Set per-channel deltas for SYNCPULSESPEC.
int syncPulseSpecParamscmd() {
  int channel = readNumber();
  double delta1 = readFloat();
  double delta2 = readFloat();

  if (channel < 1 || channel > 24) {
    SerialUSB.println("SYNCPULSESPECPARAMS error: channel must be 1-24");
    return -1;
  }

  syncPulseSpecDeltas[channel - 1].delta1 = delta1;
  syncPulseSpecDeltas[channel - 1].delta2 = delta2;

  if (verbosestatus == 1) {
    print2("SYNCPULSESPEC ch=", channel);
    SerialUSB.print("  delta1="); SerialUSB.println(delta1, 6);
    SerialUSB.print("  delta2="); SerialUSB.println(delta2, 6);
  }
  return 0;
}

// PULSESPECPARAMSALL duty, dwell
// Set the shared duty cycle and dwell for SYNCPULSESPEC.
int pulseSpecParamsAllcmd() {
  double duty = readFloat();
  double dwell = readFloat();

  if (duty < 0.0) duty = 0.0;
  if (duty > 1.0) duty = 1.0;
  if (dwell < 0.0) dwell = 0.0;

  syncPulseSpecDuty = duty;
  syncPulseSpecDwell = (unsigned long)dwell;

  if (verbosestatus == 1) {
    SerialUSB.print("SYNCPULSESPEC duty="); SerialUSB.println(duty, 4);
    print2("  dwell(us)=", (int)dwell);
  }
  return 0;
}

// RESETPULSESPEC - zero all pulse spec parameters for both PULSESPEC and SYNCPULSESPEC
// Also disables both modes and restores channels to base voltages.
int resetPulseSpeccmd() {
  // Disable and restore PULSESPEC if active
  if (pulseSpecEnabled) {
    double baseV = getDACvoltage(pulseSpecConfig.channel);
    pulseSpecEnabled = false;
    setDACvoltage(pulseSpecConfig.channel, baseV);
  }
  // Disable and restore SYNCPULSESPEC if active
  if (syncPulseSpecEnabled) {
    syncPulseSpecEnabled = false;
    for (int ch = 1; ch <= 24; ch++) {
      double baseV = getDACvoltage(ch);
      setDACvoltage(ch, baseV);
    }
    ldacIdle();
  }

  // Zero PULSESPEC config
  pulseSpecEnabled = false;
  pulseSpecConfig.channel = 0;
  pulseSpecConfig.delta1 = 0.0;
  pulseSpecConfig.delta2 = 0.0;
  pulseSpecConfig.duty = 0.5;
  pulseSpecConfig.dwell = 1000;

  // Zero SYNCPULSESPEC config
  syncPulseSpecEnabled = false;
  for (int i = 0; i < 24; i++) {
    syncPulseSpecDeltas[i].delta1 = 0.0;
    syncPulseSpecDeltas[i].delta2 = 0.0;
  }
  syncPulseSpecDuty = 0.5;
  syncPulseSpecDwell = 1000;

  if (verbosestatus == 1) {
    SerialUSB.println("All PULSESPEC and SYNCPULSESPEC parameters reset to zero/defaults");
  }
  return 0;
}

// ============================================================================
// --- NEW: Triggered Multi-Channel Pulse Table Commands ---
// ============================================================================

// TRIGGEREDPTMULTICHAN 0/1 - enable/disable triggered multi-channel pulse table
int triggeredPTMCcmd() {
  int val = readNumber();
  if (val == 1) {
    noInterrupts();
    triggeredPTMultiChanEnabled = true;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggerFired = false;
    interrupts();
    // The table now only loads the channels it actually moves. The old firmware
    // re-loaded all 24 channels with their tracked (SETVOLT) voltage on every
    // step, which also pulled back any channel left off its tracked voltage
    // (e.g. by switching here straight from PULSESPEC/SYNCPULSESPEC). Do that
    // once here, in a single LDAC update, so the starting state is the same.
    reloadAllBaseVoltages();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGEREDPTMULTICHAN mode ENABLED (all other modes disabled)");
      print2("  steps=", mcPTNumSteps);
    }
  } else {
    triggeredPTMultiChanEnabled = false;
    triggerFired = false;
    // Leave LDAC in its idle (HIGH) state
    ldacIdle();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGEREDPTMULTICHAN mode DISABLED");
    }
  }
  return val;
}

// SETPTMC channel, index, value
// channel 0 = time in us, channels 1-24 = voltage (converted to DAC code internally)
int setptmccmd() {
  int chan = readNumber();
  int idx = readNumber();
  double val = readFloat();
  int result = setMCPTvalue(chan, idx, val);
  if (result < 0) {
    SerialUSB.println("SETPTMC error: channel 0-28, index 0-499");
    return -1;
  }
  if (verbosestatus == 1) {
    print2("SETPTMC channel=", chan);
    print2("  index=", idx);
    SerialUSB.print("  value="); SerialUSB.println(val, 6);
  }
  return 0;
}

// GETPTMC channel, index
int getptmccmd() {
  int chan = readNumber();
  int idx = readNumber();
  if (chan < 0 || chan > 28 || idx < 0 || idx >= MC_PT_MAX_STEPS) {
    SerialUSB.println("GETPTMC error: channel 0-28, index 0-499");
    return -1;
  }
  if (chan >= 1 && chan <= 24) {
    SerialUSB.println(getMCPTvalueUser(chan, idx), 6);  // delta in volts
  } else {
    SerialUSB.println(getMCPTvalue(chan, idx));          // time (us) or marker (0/1)
  }
  return 0;
}

// ZEROPTMC - zero the entire multichannel pulse table
// Clears the whole multi-channel pulse table and its bookkeeping (no serial output).
void zeroptmcSilent() {
  for (int ch = 0; ch <= 28; ch++) {
    for (int t = 0; t < MC_PT_MAX_STEPS; t++) {
      mcPulseTable[ch][t] = 0;
    }
  }
  for (int t = 0; t < MC_PT_MAX_STEPS; t++) {
    mcPTLoadMask[t] = 0;
    mcPTLoadCount[t] = 0;
  }
  mcPTNumSteps = 0;
  recountMCPTActiveChannels();  // no active channels
}

int zeroptmccmd() {
  zeroptmcSilent();
  if (verbosestatus == 1) {
    SerialUSB.println("Multi-channel pulse table zeroed");
  }
  return 0;
}

// MCPTSTEPS N - set number of active time steps
int mcptstepscmd() {
  int n = readNumber();
  if (n < 0) n = 0;
  if (n > MC_PT_MAX_STEPS) n = MC_PT_MAX_STEPS;
  mcPTNumSteps = n;
  recountMCPTActiveChannels();  // active set depends on which steps are in use
  if (verbosestatus == 1) {
    print2("MC PT steps set to ", mcPTNumSteps);
  }
  return mcPTNumSteps;
}

// SETHOLDOFF N - set trigger holdoff in microseconds
int setholdoffcmd() {
  unsigned long val = (unsigned long)readNumber();
  triggerHoldoffUs = val;
  if (verbosestatus == 1) {
    print2("Trigger holdoff set to (us): ", (int)triggerHoldoffUs);
  }
  return (int)val;
}

// SETVIRTUALDWELLOFFSET N - set virtual dwell offset in microseconds
int setvirtualdwelloffsetcmd() {
  unsigned long val = (unsigned long)readNumber();
  virtualDwellOffset = val;
  if (verbosestatus == 1) {
    print2("Virtual dwell offset set to (us): ", (int)virtualDwellOffset);
  }
  return (int)val;
}

// SETVIRTUALSWEEP ch1,s1,e1,ch2,s2,e2,pts,dwell
int setvirtualsweepcmd() {
  virtualSweepConfig.channel1 = readNumber();
  virtualSweepConfig.startV1 = readFloat();
  virtualSweepConfig.stopV1 = readFloat();
  virtualSweepConfig.channel2 = readNumber();
  virtualSweepConfig.startV2 = readFloat();
  virtualSweepConfig.stopV2 = readFloat();
  virtualSweepConfig.numPoints = readNumber();
  virtualSweepConfig.dwellPerPoint = (unsigned long)readNumber();
  virtualSweepConfig.configured = true;
  if (verbosestatus == 1) {
    SerialUSB.println("Virtual sweep configured:");
    print2("  ch1=", virtualSweepConfig.channel1);
    SerialUSB.print("  startV1="); SerialUSB.println(virtualSweepConfig.startV1, 6);
    SerialUSB.print("  stopV1="); SerialUSB.println(virtualSweepConfig.stopV1, 6);
    print2("  ch2=", virtualSweepConfig.channel2);
    SerialUSB.print("  startV2="); SerialUSB.println(virtualSweepConfig.startV2, 6);
    SerialUSB.print("  stopV2="); SerialUSB.println(virtualSweepConfig.stopV2, 6);
    print2("  points=", virtualSweepConfig.numPoints);
    print2("  dwellPerPoint=", (int)virtualSweepConfig.dwellPerPoint);
  }
  return 0;
}

// TRIGGERVIRTUALSWEEP 0/1
int triggervirtualsweepcmd() {
  int val = readNumber();
  if (val == 1) {
    if (!virtualSweepConfig.configured) {
      SerialUSB.println("Error: configure virtual sweep first with SETVIRTUALSWEEP");
      return -1;
    }
    noInterrupts();
    triggerVirtualSweepEnabled = true;
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggeredPTMultiChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGERVIRTUALSWEEP mode ENABLED (all other modes disabled)");
    }
  } else {
    noInterrupts();
    triggerVirtualSweepEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGERVIRTUALSWEEP mode DISABLED");
    }
  }
  return val;
}

// SETVIRTUAL2DSWEEP chIn1,sIn1,eIn1,chIn2,sIn2,eIn2,ptsIn,dwIn,chOut1,sOut1,eOut1,chOut2,sOut2,eOut2,ptsOut,dwOut
int setvirtual2dsweepcmd() {
  virtual2DSweepConfig.innerCh1 = readNumber();
  virtual2DSweepConfig.innerStartV1 = readFloat();
  virtual2DSweepConfig.innerStopV1 = readFloat();
  virtual2DSweepConfig.innerCh2 = readNumber();
  virtual2DSweepConfig.innerStartV2 = readFloat();
  virtual2DSweepConfig.innerStopV2 = readFloat();
  virtual2DSweepConfig.innerPoints = readNumber();
  virtual2DSweepConfig.innerDwell = (unsigned long)readNumber();
  virtual2DSweepConfig.outerCh1 = readNumber();
  virtual2DSweepConfig.outerStartV1 = readFloat();
  virtual2DSweepConfig.outerStopV1 = readFloat();
  virtual2DSweepConfig.outerCh2 = readNumber();
  virtual2DSweepConfig.outerStartV2 = readFloat();
  virtual2DSweepConfig.outerStopV2 = readFloat();
  virtual2DSweepConfig.outerPoints = readNumber();
  virtual2DSweepConfig.outerDwell = (unsigned long)readNumber();
  virtual2DSweepConfig.configured = true;
  if (verbosestatus == 1) {
    SerialUSB.println("Virtual 2D sweep configured:");
    print2("  innerCh1=", virtual2DSweepConfig.innerCh1);
    print2("  innerCh2=", virtual2DSweepConfig.innerCh2);
    print2("  innerPoints=", virtual2DSweepConfig.innerPoints);
    print2("  outerCh1=", virtual2DSweepConfig.outerCh1);
    print2("  outerCh2=", virtual2DSweepConfig.outerCh2);
    print2("  outerPoints=", virtual2DSweepConfig.outerPoints);
  }
  return 0;
}

// TRIGGERVIRTUAL2DSWEEP 0/1
int triggervirtual2dsweepcmd() {
  int val = readNumber();
  if (val == 1) {
    if (!virtual2DSweepConfig.configured) {
      SerialUSB.println("Error: configure virtual 2D sweep first with SETVIRTUAL2DSWEEP");
      return -1;
    }
    noInterrupts();
    triggerVirtual2DSweepEnabled = true;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    triggerVirtualSweepEnabled = false;
    triggerSweepEnabled = false;
    triggerPTEnabled = false;
    trigger2DSweepEnabled = false;
    triggeredPTMultiChanEnabled = false;
    pulseSpecEnabled = false;
    syncPulseSpecEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGERVIRTUAL2DSWEEP mode ENABLED (all other modes disabled)");
    }
  } else {
    noInterrupts();
    triggerVirtual2DSweepEnabled = false;
    triggerSweepMChanEnabled = false;
    trigger2DSweepMChanEnabled = false;
    triggerFired = false;
    interrupts();
    if (verbosestatus == 1) {
      SerialUSB.println("TRIGGERVIRTUAL2DSWEEP mode DISABLED");
    }
  }
  return val;
}


/****************************************************
   DoMyCommand
*/
// True if any argument of the command line (every token after the command name)
// reads as NaN or infinity: the words nan / inf / infinity in any letter case,
// with or without a sign, or a number too large for a double such as 1e400.
// Used to disregard the whole command, so that such a value can never reach a
// DAC, a sweep or a table. The offending text is copied to badToken.
bool hasNonFiniteArgument(const char * commandLine, char * badToken, int badTokenSize) {
  static char scratch[COMMAND_BUFFER_LENGTH + 1];
  strncpy(scratch, commandLine, COMMAND_BUFFER_LENGTH);
  scratch[COMMAND_BUFFER_LENGTH] = NULLCHAR;
  char * tok = strtok(scratch, ", \t\r\n:;()");
  if (tok == NULL) return false;
  tok = strtok(NULL, ", \t\r\n:;()");              // skip the command name
  while (tok != NULL) {
    double v = atof(tok);                          // the same conversion readFloat() uses
    if (v != v || v > 1.0e300 || v < -1.0e300) {
      strncpy(badToken, tok, badTokenSize - 1);
      badToken[badTokenSize - 1] = NULLCHAR;
      return true;
    }
    tok = strtok(NULL, ", \t\r\n:;()");
  }
  return false;
}

bool
DoMyCommand(char * commandLine) {
  syncPulseSpecDirty = true;   // any command may change a voltage, delta, duty or dwell: recompute SYNCPULSESPEC levels on the next cycle
  //  print2("\nCommand: ", commandLine);
  int result;
  double resultd;

  // MCHAN is parsed separately so that mchan(1, 1.23, 3, 4.1) with parentheses,
  // any letter case and stray spaces is accepted.
  char * mchanArgs;
  if (matchCommandName(commandLine, "MCHAN", &mchanArgs)) {
    mchancmd(mchanArgs);
    return true;
  }
  // The multi-channel sweep commands use the same relaxed format (any case,
  // parentheses and extra spaces ignored); SET2DSWEEPMCHAN also needs the ';'.
  if (matchCommandName(commandLine, "SETSWEEPMCHAN", &mchanArgs))       { setsweepmchancmd(mchanArgs);       return true; }
  if (matchCommandName(commandLine, "SET2DSWEEPMCHAN", &mchanArgs))     { set2dsweepmchancmd(mchanArgs);     return true; }
  if (matchCommandName(commandLine, "TRIGGERSWEEPMCHAN", &mchanArgs))   { triggersweepmchancmd(mchanArgs);   return true; }
  if (matchCommandName(commandLine, "TRIGGER2DSWEEPMCHAN", &mchanArgs)) { trigger2dsweepmchancmd(mchanArgs); return true; }

  // A NaN or infinite argument (e.g. "SETVOLT 3 nan") disregards the whole command:
  // an error is printed and no output, tracked voltage, table or mode is changed.
  char badToken[24];
  if (hasNonFiniteArgument(commandLine, badToken, sizeof(badToken))) {
    SerialUSB.print("Error: '"); SerialUSB.print(badToken);
    SerialUSB.println("' is not a valid number. Command ignored, nothing changed.");
    return true;
  }

  char * ptrToCommandName = strtok(commandLine, delimiters);
  //  print2("commandName= ", ptrToCommandName);
  if (ptrToCommandName == NULL) return false;  // empty / whitespace-only line: avoid strcmp(NULL)


    // add command
  if (strcmp(ptrToCommandName, addCommandToken) == 0) 
    {                   //Modify here
    result = addCommand();
    print2(">    The sum is = ", result);
    // subtract command
    } 
  else if (strcmp(ptrToCommandName, subtractCommandToken) == 0) 
    {           //Modify here
      result = subtractCommand();                                       //K&R string.h  pg. 251
      print2(">    The difference is = ", result);
    // change channel command
    } 
  else if (strcmp(ptrToCommandName, channelCommandToken) == 0) {           //Modify here
      result = setchannel();
      if (verbosestatus==1){
      print2(">   The channel has been set to ", result);
      }
    }
  else if (strcmp(ptrToCommandName, chanreadCommandToken) == 0) {           //Modify here
      result = getchannel();
      SerialUSB.println(result);
//      if (verbosestatus==1){    
//      SerialUSB.println(result);
//      }
      //print2(">   The channel has been set to ", result);
    }  
  else if (strcmp(ptrToCommandName, voltageCommandToken) == 0) {           //Modify here
      result = setvoltagecmd();                                  //K&R string.h  pg. 251
      if (verbosestatus==1){
      SerialUSB.println(">   The voltage has been set to ");
      SerialUSB.println(result,8);
      }
    }
  else if (strcmp(ptrToCommandName, testCommandToken) == 0) {           //Modify here
      result = testcmd();  
      SerialUSB.println("Identify voltages set to channel * 0.1V (neglecting voltage dividers)");
    }
  else if (strcmp(ptrToCommandName, vgndCommandToken) == 0) {           //Modify here
      result = vgndcmd();
      if (verbosestatus==1){
        print2(">   All voltages set to zero", result);
    } }
  else if (strcmp(ptrToCommandName, voltreadCommandToken) == 0) {           //Modify here
      resultd = getvoltagecmd();
                                      
      SerialUSB.println(resultd,8);
     }
  else if (strcmp(ptrToCommandName, idCommandToken) == 0) {           //Modify here
      SerialUSB.println(identify);
      //SerialUSB.println("SigillitoDAC_VShize_SN001 updated MAY 1 2023 - GREEN LEDS");
    }
  else if (strcmp(ptrToCommandName, helpCommandToken) == 0) {           //Modify here
      //result = setvoltagecmd();                                 //K&R string.h  pg. 251
      SerialUSB.println("Commands:  SETVOLT A B sets voltage B on channel A, CH XX - sets channel -- CH? - query channel -- VOLT X.XXXXXXX -- sets voltage for selected channel -- VOLT? - query voltage -- TEST - sets channel to channel number divided by 10 volts -- VGND - set all channels to virtual ground of zero -- *IDN? - query device name");
      SerialUSB.println("Multi-channel set: MCHAN ch1,v1,ch2,v2,... -- loads each channel, then updates all together with one LDAC pulse (up to 24 pairs, any order)");
      SerialUSB.println("Multi-channel sweep: SETSWEEPMCHAN ch,start,stop,...,points,dwell -- TRIGGERSWEEPMCHAN 0/1 -- SET2DSWEEPMCHAN inner group ; outer group -- TRIGGER2DSWEEPMCHAN 0/1");
      SerialUSB.println("Trigger commands: TRIGGERSWEEP 0/1 -- TRIGGERPT 0/1 -- TRIGGER2DSWEEP 0/1 -- *TRG software trigger");
      SerialUSB.println("Sweep: SETSWEEP ch,startV,stopV,points,dwellPerPoint");
      SerialUSB.println("2D Sweep: SET2DSWEEP chInner,startInner,stopInner,ptsInner,dwellInner,chOuter,startOuter,stopOuter,ptsOuter,dwellOuter");
      SerialUSB.println("Pulse table: PTLENGTH N -- SETPT step,time,channel,voltage -- CLEARPT (ch 25-28 = markers)");
      SerialUSB.println("Pulse spec: PULSESPEC 0/1 -- PULSESPECPARAMS channel,delta1,delta2,duty,dwell");
      SerialUSB.println("Sync pulse spec: SYNCPULSESPEC 0/1 -- SYNCPULSESPECPARAMS channel,delta1,delta2 -- PULSESPECPARAMSALL duty,dwell -- RESETPULSESPEC");
      SerialUSB.println("Multi-ch PT: TRIGGEREDPTMULTICHAN 0/1 -- SETPTMC ch,index,value -- GETPTMC ch,index -- ZEROPTMC -- MCPTSTEPS N (ch 25-28 = markers)");
      SerialUSB.print("Markers: pins "); SerialUSB.print(marker1pin_h); SerialUSB.print(","); SerialUSB.print(marker2pin_h); SerialUSB.print(","); SerialUSB.print(marker3pin_h); SerialUSB.print(","); SerialUSB.println(marker4pin_h);
      SerialUSB.print("Dwell: SETDWELLOFFSET N (current offset = "); SerialUSB.print(dwellOffset); SerialUSB.print(" us, allch offset = "); SerialUSB.print(allChannelDwellOffset); SerialUSB.println(" us).");
      SerialUSB.print("Sync dwell: SETSYNCDWELLOFFSET one,all (1-channel offset = "); SerialUSB.print(oneChannelSyncDwellOffset); SerialUSB.print(" us, 24-channel offset = "); SerialUSB.print(allChannelDwellOffset); SerialUSB.println(" us; interpolated for 2-23 channels).");
      SerialUSB.print("Trigger latency: PRELOAD 0/1 -- first update of every triggered mode is staged in the DACs and latched by the trigger itself (currently "); SerialUSB.print(preloadEnabled ? "ON" : "OFF"); SerialUSB.println(").");
      SerialUSB.println("Timing test: TESTTIMING1..24 / TESTTIMINGALL [dwell_us] [cycles] [amplitude_V] [first_ch] -- square wave on n channels through the pulse-table code, reports us per step (dwell 0 = raw overhead). Clears the MC pulse table.");
    }
  else if (strcmp(ptrToCommandName, initCommandToken) == 0) {           //Modify here
      initDACS();
      if (verbosestatus==1){
            SerialUSB.println("All DACs initialized and ungrounded with output of 0V");
      }
      }
  
  else if (strcmp(ptrToCommandName, railpCommandToken) == 0) {           //Modify here
      prailDACS();
      if (verbosestatus==1){
            SerialUSB.println("DACS are railed positive");
      }
      }

  else if (strcmp(ptrToCommandName, railnCommandToken) == 0) {           //Modify here
      nrailDACS();
      if (verbosestatus==1){
            SerialUSB.println("DACS are railed negative");
      }
      }
  else if (strcmp(ptrToCommandName, volt2CommandToken) == 0) {           //Modify here
      setvoltage2cmd();
      }         
  else if (strcmp(ptrToCommandName, verboseCommandToken) == 0) {           //Modify here
      result = verboseset();
      if (verbosestatus==1){
            SerialUSB.println("Verbose mode turned on - this is good for debugging but will slow things down");
      }
      else{
            SerialUSB.println("Verbose mode turned off - this is good for running fast");
      }
      
    } 
  // [shize]
  else if (strcmp(ptrToCommandName, rampCommandToken) == 0) {
    result = rampcmd();
    if (verbosestatus == 1) {
      SerialUSB.println("Ramped channel");
      SerialUSB.println(currentchannel);
    }
  }
  else if (strcmp(ptrToCommandName, unarmCommandToken) == 0) {
    result = unarmcmd();
    if (verbosestatus == 1) {
      SerialUSB.println("Unarm ramp trigger");
      SerialUSB.println(currentchannel);
    }
  }
  // --- NEW COMMANDS ---
  else if (strcmp(ptrToCommandName, triggerSweepCommandToken) == 0) {
    triggerSweepcmd();
  }
  else if (strcmp(ptrToCommandName, triggerPTCommandToken) == 0) {
    triggerPTcmd();
  }
  else if (strcmp(ptrToCommandName, ptLengthCommandToken) == 0) {
    ptLengthcmd();
  }
  else if (strcmp(ptrToCommandName, setPTCommandToken) == 0) {
    setPTcmd();
  }
  else if (strcmp(ptrToCommandName, clearPTCommandToken) == 0) {
    clearPTcmd();
  }
  else if (strcmp(ptrToCommandName, setSweepCommandToken) == 0) {
    setSweepcmd();
  }
  else if (strcmp(ptrToCommandName, softTrigCommandToken) == 0) {
    softTrigcmd();
  }
  else if (strcmp(ptrToCommandName, trigger2DSweepCommandToken) == 0) {
    trigger2DSweepcmd();
  }
  else if (strcmp(ptrToCommandName, set2DSweepCommandToken) == 0) {
    set2DSweepcmd();
  }
  else if (strcmp(ptrToCommandName, setDwellOffsetCommandToken) == 0) {
    setDwellOffsetcmd();
  }
  else if (strcmp(ptrToCommandName, setSyncDwellOffsetCommandToken) == 0) {
    setsyncdwelloffsetcmd();
  }
  else if (strcmp(ptrToCommandName, preloadCommandToken) == 0) {
    preloadcmd();
  }
  else if (strncmp(ptrToCommandName, "TESTTIMING", 10) == 0) {
    testtimingcmd(ptrToCommandName + 10);
  }
  else if (strcmp(ptrToCommandName, pulseSpecCommandToken) == 0) {
    pulseSpeccmd();
  }
  else if (strcmp(ptrToCommandName, pulseSpecParamsCommandToken) == 0) {
    pulseSpecParamscmd();
  }
  else if (strcmp(ptrToCommandName, syncPulseSpecCommandToken) == 0) {
    syncPulseSpeccmd();
  }
  else if (strcmp(ptrToCommandName, syncPulseSpecParamsCommandToken) == 0) {
    syncPulseSpecParamscmd();
  }
  else if (strcmp(ptrToCommandName, pulseSpecParamsAllCommandToken) == 0) {
    pulseSpecParamsAllcmd();
  }
  else if (strcmp(ptrToCommandName, resetPulseSpecCommandToken) == 0) {
    resetPulseSpeccmd();
  }
  else if (strcmp(ptrToCommandName, triggeredPTMCCommandToken) == 0) {
    triggeredPTMCcmd();
  }
  else if (strcmp(ptrToCommandName, setptmcCommandToken) == 0) {
    setptmccmd();
  }
  else if (strcmp(ptrToCommandName, getptmcCommandToken) == 0) {
    getptmccmd();
  }
  else if (strcmp(ptrToCommandName, zeroptmcCommandToken) == 0) {
    zeroptmccmd();
  }
  else if (strcmp(ptrToCommandName, mcptstepsCommandToken) == 0) {
    mcptstepscmd();
  }
  else if (strcmp(ptrToCommandName, setHoldoffCommandToken) == 0) {
    setholdoffcmd();
  }
  else if (strcmp(ptrToCommandName, setVirtualDwellOffsetCommandToken) == 0) {
    setvirtualdwelloffsetcmd();
  }
  else if (strcmp(ptrToCommandName, setVirtualSweepCommandToken) == 0) {
    setvirtualsweepcmd();
  }
  else if (strcmp(ptrToCommandName, triggerVirtualSweepCommandToken) == 0) {
    triggervirtualsweepcmd();
  }
  else if (strcmp(ptrToCommandName, setVirtual2DSweepCommandToken) == 0) {
    setvirtual2dsweepcmd();
  }
  else if (strcmp(ptrToCommandName, triggerVirtual2DSweepCommandToken) == 0) {
    triggervirtual2dsweepcmd();
  }
  else {
      nullCommand(ptrToCommandName);
    }
  return true;
}
