#include <Arduino.h>
#include <WiFi.h>
#include "mbedtls/md.h"
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <list>
#include <mutex>
#include "mining.h"
#include "utils.h"
#include "monitor.h"
#include "wManager.h"
#include "drivers/storage/storage.h"
#include "drivers/devices/device.h"
#include "currency.h"
#include "timeutil.h"
#ifdef M5STICK_C_PLUS2
#include "m5stickPlus2Hw.h"
#endif

extern uint32_t templates;
extern uint64_t totalKHashes;
extern uint32_t elapsedKHs;
extern uint64_t upTime;

extern volatile uint32_t shares; // increase if blockhash has 32 bits of zeroes
extern volatile uint32_t valids; // increased if blockhash <= targethalfshares

extern double best_diff; // track best diff

extern monitor_data mMonitor;

//from saved config
extern TSettings Settings; 
bool invertColors = false;

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "europe.pool.ntp.org", 3600, 60000);
global_data gData; // Legacy compatibility only.

// Legacy pool symbols retained until callers are cleaned up.
int poolApiStyle = 0;

// Changes from the LAN settings page that applyPendingSettings() applies on
// this task (see monitor.h).
static int s_appliedTimezone = DEFAULT_TIMEZONE;      // offset timeClient has


void setup_monitor(void){
    /******** TIME ZONE SETTING *****/

    timeClient.begin();

    // Adjust offset depending on your zone
    // GMT +2 in seconds (zona horaria de Europa Central)
    s_appliedTimezone = Settings.Timezone;
    timeClient.setTimeOffset(3600 * s_appliedTimezone);

    Serial.println("TimeClient setup done");
}







// Legacy market interfaces: no network requests.
void updateGlobalData(void) {}
String getBlockHeight(void) { return "--"; }
String getBTCprice(void) { return "--"; }

unsigned long mTriggerUpdate = 0;
unsigned long initialMillis = millis();
unsigned long initialTime = 0;

// ---------------------------------------------------------------------------
// Clock
//
// initialTime is local STANDARD time (UTC + Settings.Timezone hours, as the
// NTP client returns it) taken at millis() == mTriggerUpdate.
//  - AUTO_DST_EU: Settings.Timezone is the winter offset (1 for France) and
//    the EU summer-time hour is added on top, so the clock changes by itself
//    on the last Sundays of March and October.
//  - M5StickC Plus2: until the first NTP answer the time comes from the
//    on-board BM8563 RTC (kept in UTC, written after every NTP sync), so the
//    clock is right as soon as the stick is switched on, even without WiFi.
// ---------------------------------------------------------------------------
#ifdef M5STICK_C_PLUS2
// Read once, by the monitor task only. Other tasks (web server) only look at
// the result once s_rtcOk is set, after both values are fully written: a
// 64-bit value read while the other core writes it could come out half old,
// half new.
static bool s_rtcTried = false;
static volatile bool s_rtcOk = false;
static int64_t s_rtcUtc = 0;            // RTC time read at boot...
static unsigned long s_rtcMillis = 0;   // ...at this millis()

static void rtcSeedOnce()
{
  if (s_rtcTried) return;
  s_rtcTried = true;
  int64_t utc;
  if (plus2RtcRead(utc)) {
    s_rtcUtc = utc;
    s_rtcMillis = millis();
    __sync_synchronize(); // both stored before the flag is seen by the other core
    s_rtcOk = true;
    Serial.println("Clock set from the on-board RTC");
  } else {
    Serial.println("On-board RTC not set yet (waiting for NTP)");
  }
}
#endif

// UTC now, from NTP if synced, otherwise from the RTC (Plus2). False if neither.
// seedRtc: only the monitor task may read the RTC chip (see rtcSeedOnce).
static bool utcNow(int64_t &utc, bool seedRtc = true)
{
  if (mTriggerUpdate != 0) {
    utc = (int64_t)(initialTime + (millis() - mTriggerUpdate) / 1000) - 3600L * s_appliedTimezone;
    return true;
  }
#ifdef M5STICK_C_PLUS2
  if (seedRtc) rtcSeedOnce();
  if (s_rtcOk) {
    __sync_synchronize();
    utc = s_rtcUtc + (int64_t)((millis() - s_rtcMillis) / 1000);
    return true;
  }
#endif
  return false;
}

// Summer-time offset in seconds for a UTC time (0 without AUTO_DST_EU)
static long dstOffsetAt(int64_t utc)
{
#ifdef AUTO_DST_EU
  return tu_euSummerTime(utc) ? 3600 : 0;
#else
  (void)utc;
  return 0;
#endif
}

long currentDstOffset(void)
{
  int64_t utc;
  return utcNow(utc, false) ? dstOffsetAt(utc) : 0; // also called from the web server task
}

// Local wall-clock time in seconds since 1970 (what the screens show).
static int64_t localNow()
{
  int64_t utc;
  if (!utcNow(utc)) // not set yet: elapsed time since boot (screens show "--")
    return (int64_t)(initialTime + (millis() - mTriggerUpdate) / 1000);
  return utc + 3600L * s_appliedTimezone + dstOffsetAt(utc);
}

// Report whether the clock has synchronized.
bool isTimeSynced(void)
{
  int64_t utc;
  return utcNow(utc);
}
bool isBlockHeightKnown(void) { return false; }
uint32_t getBlockHeightValue(void) { return 0; }

// Local date and time WITHOUT ever starting an NTP request (NTPClient is not
// thread safe and is driven by the monitor task): for the web server task.
bool getLocalClock(int &hour, int &minute, int &second, int &day, int &month, int &year)
{
  int64_t utc;
  if (!utcNow(utc, false)) // web server task: never touches the RTC chip itself
    return false;
  const int64_t now = utc + 3600L * s_appliedTimezone + dstOffsetAt(utc);
  const int64_t days = tu_daysOf(now);
  const int64_t secs = now - days * 86400;
  hour = secs / 3600;
  minute = secs % 3600 / 60;
  second = secs % 60;
  unsigned m, d;
  tu_civilFromDays(days, year, m, d);
  month = m;
  day = d;
  return true;
}
unsigned int getBTCpriceValue(void) { return 0; }

void getTime(unsigned long* currentHours, unsigned long* currentMinutes, unsigned long* currentSeconds){
  
  //Check if need an NTP call to check current time
  if((mTriggerUpdate == 0) || (millis() - mTriggerUpdate > UPDATE_PERIOD_h * 60 * 60 * 1000)){ //60 sec. * 60 min * 1000ms
    if(WiFi.status() == WL_CONNECTED) {
        // initialTime and mTriggerUpdate must always change together: taking
        // a new initialTime after a FAILED sync (old mTriggerUpdate kept)
        // counted the time since the last good sync twice, so the clock ran
        // up to several hours ahead until an NTP request succeeded again.
        if(timeClient.update()) { //NTP call to get current time
            mTriggerUpdate = millis();
            initialTime = timeClient.getEpochTime(); // Guarda la hora inicial (en segundos desde 1970)
            Serial.println("TimeClient NTPupdateTime");
#ifdef M5STICK_C_PLUS2
            if (plus2RtcWrite((int64_t)initialTime - 3600L * s_appliedTimezone))
                Serial.println("On-board RTC set from NTP");
#endif
        }
    }
  }

  const int64_t now = localNow();
  const int64_t secs = now - tu_daysOf(now) * 86400; // seconds into the day

  // convierte la hora actual en horas, minutos y segundos
  *currentHours = secs / 3600;
  *currentMinutes = secs % 3600 / 60;
  *currentSeconds = secs % 60;
}

// UTC now; false until the clock has been set (NTP, or the RTC on the Plus2).
// With sync (monitor task only) the NTP call is made here when it is due, as
// getTime() does.
bool getUtcTime(time_t &utc, bool sync){
  if (sync) {
    unsigned long h, m, s;
    getTime(&h, &m, &s);
  }
  int64_t u;
  if (!utcNow(u, sync)) return false; // sync == monitor task: the only one allowed to read the RTC chip
  utc = (time_t)u;
  return true;
}

String getDate(){
  int y; unsigned m, d;
  tu_civilFromDays(tu_daysOf(localNow()), y, m, d);

  char currentDate[20];
  snprintf(currentDate, sizeof(currentDate), "%02u/%02u/%04d", d, m, y);
  return String(currentDate);
}

String getTime(void){
  unsigned long currentHours, currentMinutes, currentSeconds;
  getTime(&currentHours, &currentMinutes, &currentSeconds);

  char LocalHour[24];
  snprintf(LocalHour, sizeof(LocalHour), "%02lu:%02lu", currentHours, currentMinutes);
  
  String mystring(LocalHour);
  return LocalHour;
}

enum EHashRateScale
{
  HashRateScale_99KH,
  HashRateScale_999KH,
  HashRateScale_9MH
};

static EHashRateScale s_hashrate_scale = HashRateScale_99KH;
static uint32_t s_skip_first = 3;
static double s_top_hashrate = 0.0;

static std::list<double> s_hashrate_avg_list;
static double s_hashrate_summ = 0.0;
static uint8_t s_hashrate_recalc = 0;

String getCurrentHashRate(unsigned long mElapsed)
{
  double hashrate = (double)elapsedKHs * 1000.0 / (double)mElapsed;

  s_hashrate_summ += hashrate;
  s_hashrate_avg_list.push_back(hashrate);
  if (s_hashrate_avg_list.size() > 10)
  {
    s_hashrate_summ -= s_hashrate_avg_list.front();
    s_hashrate_avg_list.pop_front();
  }

  ++s_hashrate_recalc;
  if (s_hashrate_recalc == 0)
  {
    s_hashrate_summ = 0.0;
    for (auto itt = s_hashrate_avg_list.begin(); itt != s_hashrate_avg_list.end(); ++itt)
      s_hashrate_summ += *itt;
  }

  double avg_hashrate = s_hashrate_summ / (double)s_hashrate_avg_list.size();
  if (avg_hashrate < 0.0)
    avg_hashrate = 0.0;

  if (s_skip_first > 0)
  {
    s_skip_first--;
  } else
  {
    if (avg_hashrate > s_top_hashrate)
    {
      s_top_hashrate = avg_hashrate;
      if (avg_hashrate > 999.9)
        s_hashrate_scale = HashRateScale_9MH;
      else if (avg_hashrate > 99.9)
        s_hashrate_scale = HashRateScale_999KH;
    }
  }

  switch (s_hashrate_scale)
  {
    case HashRateScale_99KH:
      return String(avg_hashrate, 2);
    case HashRateScale_999KH:
      return String(avg_hashrate, 1);
    default:
      // No room for a decimal from 1 MH/s up, but a miner that hovers around
      // it keeps the decimal whenever it reads below.
      if (avg_hashrate < 999.95)
        return String(avg_hashrate, 1);
      return String((int)avg_hashrate );
  }
}

mining_data getMiningData(unsigned long mElapsed)
{
  mining_data data;

  char best_diff_string[16] = {0};
  suffix_string(getBestDiff(), best_diff_string, 16, 0);

  char timeMining[24] = {0}; // [15] overflowed from 10000 days
  uint64_t tm = upTime;
  int secs = tm % 60;
  tm /= 60;
  int mins = tm % 60;
  tm /= 60;
  int hours = tm % 24;
  int days = tm / 24;
  snprintf(timeMining, sizeof(timeMining), "%01d  %02d:%02d:%02d", days, hours, mins, secs);

  data.completedShares = shares;
  data.totalMHashes = String((unsigned long)(getTotalHashes() / 1000000));
  data.totalKHashes = String((unsigned long long)totalKHashes);
  data.currentHashRate = getCurrentHashRate(mElapsed);
  data.templates = templates;
  data.bestDiff = best_diff_string;
  data.timeMining = timeMining;
  data.valids = valids;
  data.temp = String(temperatureRead(), 0);
  data.currentTime = getTime();

  return data;
}

clock_data getClockData(unsigned long mElapsed)
{
  clock_data data;

  data.completedShares = shares;
  data.totalKHashes = String((unsigned long long)totalKHashes);
  data.currentHashRate = getCurrentHashRate(mElapsed);
  data.btcPrice = "--";
  data.blockHeight = "--";
  data.currentTime = getTime();
  data.currentDate = getDate();

  return data;
}

clock_data_t getClockData_t(unsigned long mElapsed)
{
  clock_data_t data;

  data.valids = valids;
  data.currentHashRate = getCurrentHashRate(mElapsed);
  getTime(&data.currentHours, &data.currentMinutes, &data.currentSeconds);

  return data;
}

coin_data getCoinData(unsigned long mElapsed)
{
  coin_data data;

  data.completedShares = shares;
  data.totalKHashes = String((unsigned long long)totalKHashes);
  data.currentHashRate = getCurrentHashRate(mElapsed);
  data.btcPrice = "--";
  data.currentTime = getTime();
#ifdef SCREEN_FEES_ENABLE
  data.hourFee = "--";
  data.fastestFee = "--";
  data.economyFee = "--";
  data.minimumFee = "--";
#endif
  data.halfHourFee = "--";
  data.netwrokDifficulty = "--";
  data.globalHashRate = "--";
  data.blockHeight = "--";

  data.progressPercent = 0;
  data.remainingBlocks = "--";

  return data;
}

// Legacy settings interface retained for other firmware modules.
void requestCurrencyChange(const char *code) {
    (void)code;
}

String currencySetting(void) {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    return Settings.Currency;
}

void applyPendingSettings(void) {
    const int tz = Settings.Timezone;
    if (tz != s_appliedTimezone) {
        // initialTime was taken with the old offset in it: shift it, so the
        // clock moves now rather than at the next NTP sync (hours away).
        if (initialTime != 0)
            initialTime += (long)(tz - s_appliedTimezone) * 3600;
        timeClient.setTimeOffset(3600 * tz);
        s_appliedTimezone = tz;
    }
}

// Legacy web-monitor hooks. No market requests or tracking state remain.
void noteWebMonitorOpened(void) {}
void noteWebMonitorPoll(void) {}
void webMonitorDataTick(void) {}
