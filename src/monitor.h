#ifndef MONITOR_API_H
#define MONITOR_API_H

#include <Arduino.h>

// DIY Elektronics Miner
// Monitor states
#define SCREEN_MINING   0
#define SCREEN_CLOCK    1
#define SCREEN_GLOBAL   2
#define NO_SCREEN       3

// Time update period
#define UPDATE_PERIOD_h 5

// External cryptocurrency market and pool APIs removed.


// Legacy display compatibility
#define NEXT_HALVING_EVENT 1050000
#define HALVING_BLOCKS 210000

enum NMState {
  NM_waitingConfig,
  NM_Connecting,
  NM_hashing
};

// Miner operating status
typedef struct {
  NMState NerdStatus;
} monitor_data;

// Legacy display compatibility
typedef struct {
  String globalHash;
  String currentBlock;
  String difficulty;
  String blocksHalving;
  float progressPercent;
  int remainingBlocks;
  int halfHourFee;
#ifdef NERDMINER_T_HMI
  int fastestFee;
  int hourFee;
  int economyFee;
  int minimumFee;
#endif
} global_data;

// Local mining statistics
typedef struct {
  String completedShares;
  String totalMHashes;
  String totalKHashes;
  String currentHashRate;
  String templates;
  String bestDiff;
  String timeMining;
  String valids;
  String temp;
  String currentTime;
} mining_data;

// Clock display statistics
typedef struct {
  String completedShares;
  String totalKHashes;
  String currentHashRate;
  String btcPrice;
  String blockHeight;
  String currentTime;
  String currentDate;
} clock_data;

typedef struct {
  String currentHashRate;
  String valids;
  unsigned long currentHours;
  unsigned long currentMinutes;
  unsigned long currentSeconds;
} clock_data_t;

// Legacy display compatibility
typedef struct {
  String completedShares;
  String totalKHashes;
  String currentHashRate;
  String btcPrice;
  String currentTime;
  String halfHourFee;
#ifdef NERDMINER_T_HMI
  String hourFee;
  String fastestFee;
  String economyFee;
  String minimumFee;
#endif
  String netwrokDifficulty;
  String globalHashRate;
  String blockHeight;
  float progressPercent;
  String remainingBlocks;
} coin_data;

// Monitor initialization
void setup_monitor(void);

// Local mining and clock functions
mining_data getMiningData(unsigned long mElapsed);
clock_data getClockData(unsigned long mElapsed);
coin_data getCoinData(unsigned long mElapsed);
clock_data_t getClockData_t(unsigned long mElapsed);

// Clock and timezone functions
bool getUtcTime(time_t &utc, bool sync = false);
bool isTimeSynced(void);

bool getLocalClock(
  int &hour,
  int &minute,
  int &second,
  int &day,
  int &month,
  int &year
);

long currentDstOffset(void);

// Legacy market compatibility functions
bool isBlockHeightKnown(void);
unsigned int getBTCpriceValue(void);
uint32_t getBlockHeightValue(void);

// Settings management
void requestCurrencyChange(const char *code);
String currencySetting(void);
void applyPendingSettings(void);

// Web monitor compatibility functions
void noteWebMonitorOpened(void);
void noteWebMonitorPoll(void);
void webMonitorDataTick(void);

#endif // MONITOR_API_H