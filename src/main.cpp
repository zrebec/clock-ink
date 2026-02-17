#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
const char *wifiName = "FriskyNet";
const char *wifiPass = "parCLS@15hm,sME";

// Global variables for drawn only importants
int prev_today = -1;    // Last drawn day of week (-1 = not drawn yet)
char prev_dat[13] = ""; // Last drawn date string
char prev_cas[9] = "";  // Last drawn time string
int prev_batt = -1;     // Last drawn battery level
int prev_race_day = -1; // Last drawn race countdown day

// Setup the F1 races
struct Race
{
  const char *name;
  int day, month, year;
};
const Race races[] = {
    {"VC Australie", 8, 3, 2026},
    {"VC Ciny", 15, 3, 2026},
    {"VC Japonska", 29, 3, 2026},
    {"VC Bahrajnu", 12, 4, 2026},
    {"VC S. Arabie", 19, 4, 2026},
    {"VC Miami", 3, 5, 2026},
    {"VC Kanady", 24, 5, 2026},
    {"VC Monaka", 7, 6, 2026},
    {"VC Barcelony", 14, 6, 2026},
    {"VC Rakuska", 28, 6, 2026},
    {"VC V. Britanie", 5, 7, 2026},
    {"VC Belgicka", 19, 7, 2026},
    {"VC Madarska", 26, 7, 2026},
    {"VC Holandska", 23, 8, 2026},
    {"VC Talianska", 6, 9, 2026},
    {"VC Spanielska", 13, 9, 2026},
    {"VC Azerbajdzanu", 26, 9, 2026},
    {"VC Singapuru", 11, 10, 2026},
    {"VC USA", 25, 10, 2026},
    {"VC Mexika", 1, 11, 2026},
    {"VC Sao Paula", 8, 11, 2026},
    {"VC Las Vegas", 22, 11, 2026},
    {"VC Kataru", 29, 11, 2026},
    {"VC Abu Zabi", 6, 12, 2026}};
const int raceCount = sizeof(races) / sizeof(races[0]);

void setup()
{
  M5.begin();
  setCpuFrequencyMhz(80);  // 80MHz namiesto 240MHz
  Serial.begin(115200);

  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED)
  {
    // Try to sync time via WiFi, but don't depend on it
    WiFi.begin(wifiName, wifiPass);
    int retries = 15;
    while (WiFi.status() != WL_CONNECTED && retries-- > 0)
    {
      delay(800);
      Serial.printf("\nStill not connected to Wifi. %d retries left", retries);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.printf("\nConnected to WiFi %s!", wifiName);

      // Sync time via NTP
      configTime(3600, 0, "sk.pool.ntp.org", "time.google.com");
      delay(5000);

      struct tm timeinfo;
      int ntp_retries = 10;
      while (!getLocalTime(&timeinfo) && ntp_retries-- > 0)
      {
        delay(500);
      }

      // Only update RTC if NTP actually returned valid time
      if (ntp_retries > 0 && timeinfo.tm_year > 100)  // year > 2000
      {
        m5::rtc_datetime_t dt;
        dt.date.year = timeinfo.tm_year + 1900;
        dt.date.month = timeinfo.tm_mon + 1;
        dt.date.date = timeinfo.tm_mday;
        dt.time.hours = timeinfo.tm_hour;
        dt.time.minutes = timeinfo.tm_min;
        dt.time.seconds = timeinfo.tm_sec;
        M5.Rtc.setDateTime(dt);
        Serial.printf("\nRTC synced: %02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
      }
      else
      {
        Serial.println("\nNTP failed, keeping RTC time");
      }

      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
    }
    else
    {
      Serial.println("\nNo WiFi, using RTC time");
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
    }
    M5.Display.clear(TFT_WHITE);
  } else
  {
    Serial.println("Woke from deep sleep, using RTC");
  }
  // Display init
  M5.Display.setTextColor(TFT_BLACK);
}

void loop()
{
  auto dt = M5.Rtc.getDateTime();

  // === Calculate layout — change start_y to shift everything ===
  int margin = 5;
  int start_y = 10; // <<< CHANGE THIS to move everything up/down
  int gap = 20;     // Gap between sections

  // Date dimensions (need font set to measure)
  M5.Display.setFont(&fonts::Font4);
  M5.Display.setTextSize(1);
  int date_h = M5.Display.fontHeight();
  int dy = start_y;

  // Time dimensions
  M5.Display.setFont(&fonts::Font7);
  M5.Display.setTextSize(1);
  int time_h = M5.Display.fontHeight();
  int ty = dy + date_h + gap;
  // REMOVE THIS, riešiš to vyššie: int ty = dy + 50;

  // Day bar dimensions
  M5.Display.setFont(&fonts::Font2);
  M5.Display.setTextSize(1);
  int bar_h = M5.Display.fontHeight() + 4;
  int by = ty + time_h + (gap / 2);

  // Battery position
  int bat_y = M5.Display.height() - 20;

  // Buffers for date and time
  char cas_buf[9];
  char dat_buf[13];
  sprintf(cas_buf, "%02u:%02u", (uint8_t)dt.time.hours, (uint8_t)dt.time.minutes);
  sprintf(dat_buf, "%02u.%02u.%u", (uint8_t)dt.date.date, (uint8_t)dt.date.month, dt.date.year);

  // Center date horizontally
  M5.Display.setFont(&fonts::Font4);
  int date_w = M5.Display.textWidth(dat_buf);
  int dx = (M5.Display.width() - date_w) / 2;

  // Center time horizontally
  M5.Display.setFont(&fonts::Font7);
  int time_w = M5.Display.textWidth(cas_buf);
  int tx = (M5.Display.width() - time_w) / 2;

  // Draw Date — only if changed
  if (strcmp(dat_buf, prev_dat) != 0)
  {
    M5.Display.setFont(&fonts::Font4);
    M5.Display.setTextSize(1);
    M5.Display.fillRect(dx - margin, dy - margin, date_w + 2 * margin, date_h + 2 * margin, TFT_WHITE);
    M5.Display.setCursor(dx, dy);
    M5.Display.print(dat_buf);
    strcpy(prev_dat, dat_buf);
  }

  // Draw Time — only if changed
  if (strcmp(cas_buf, prev_cas) != 0)
  {
    M5.Display.setFont(&fonts::Font7);
    M5.Display.setTextSize(1);
    M5.Display.fillRect(tx - margin, ty - margin, time_w + 2 * margin, time_h + 2 * margin, TFT_WHITE);
    M5.Display.setCursor(tx, ty);
    M5.Display.print(cas_buf);
    strcpy(prev_cas, cas_buf);
  }

  // Draw day of week bar
  const char *days[] = {"Po", "Ut", "St", "Ct", "Pi", "So", "Ne"};

  // Convert RTC date to day of week using mktime
  struct tm t = {};
  t.tm_year = dt.date.year - 1900;
  t.tm_mon = dt.date.month - 1;
  t.tm_mday = dt.date.date;
  mktime(&t);

  // tm_wday: 0=Sunday, we need Monday=0, so shift it
  int today = (t.tm_wday + 6) % 7;

  // Draw day bar — only if day changed
  if (today != prev_today)
  {
    M5.Display.setFont(&fonts::Font2);
    M5.Display.setTextSize(1);
    int day_w = M5.Display.width() / 7;
    for (int i = 0; i < 7; i++)
    {
      int x = i * day_w;
      if (i == today)
      {
        M5.Display.fillRect(x, by, day_w, bar_h, TFT_BLACK);
        M5.Display.setTextColor(TFT_WHITE);
      }
      else
      {
        M5.Display.fillRect(x, by, day_w, bar_h, TFT_WHITE);
        M5.Display.setTextColor(TFT_BLACK);
      }
      int tw = M5.Display.textWidth(days[i]);
      M5.Display.setCursor(x + (day_w - tw) / 2, by + 2);
      M5.Display.print(days[i]);
    }
    M5.Display.setTextColor(TFT_BLACK);
    prev_today = today;
  }

  // Drawing next Grand Prix
  if (today != prev_race_day) {
    // Find next race and calculate days remaining
    struct tm now = {};
    now.tm_year = dt.date.year - 1900;
    now.tm_mon = dt.date.month - 1;
    now.tm_mday = dt.date.date;
    now.tm_hour = 12; // Noon to avoid DST edge cases
    time_t now_t = mktime(&now);

    int nextRace = -1;
    int daysLeft = 0;
    for (int i = 0; i < raceCount; i++)
    {
      struct tm race = {};
      race.tm_year = races[i].year - 1900;
      race.tm_mon = races[i].month - 1;
      race.tm_mday = races[i].day;
      race.tm_hour = 12;
      time_t race_t = mktime(&race);

      int diff = (race_t - now_t) / 86400; // Seconds to days
      if (diff >= 0)
      {
        nextRace = i;
        daysLeft = diff;
        break; // First future race found
      }
    }

    // Display next race countdown
    if (nextRace >= 0)
    {
      char race_buf[32];
      sprintf(race_buf, "%s: %dd", races[nextRace].name, daysLeft);

      M5.Display.setFont(&fonts::DejaVu18);
      M5.Display.setTextSize(1);
      int race_w = M5.Display.textWidth(race_buf);
      int rx = (M5.Display.width() - race_w) / 2;
      // Position between day bar and battery
      int ry = by + (gap / 2) + bar_h;
      int rh = M5.Display.fontHeight();

      M5.Display.fillRect(0, ry, M5.Display.width(), rh + 2, TFT_WHITE);
      M5.Display.setCursor(rx, ry);
      M5.Display.print(race_buf);
    }
    prev_race_day = today;
  }

  // Draw battery level — only if changed
  int batt = M5.Power.getBatteryLevel();
  if (batt != prev_batt)
  {
    char batt_buf[8];
    sprintf(batt_buf, "%d%%", batt);
    M5.Display.setFont(&fonts::Font2);
    M5.Display.setTextSize(1);

    // Position: bottom-right corner
    int bx = M5.Display.width() - 45;
    // REMOVE THIS, riešiš to vyššie: int bat_y = by + 30;
    int bw = 50;
    int bh = M5.Display.fontHeight() + 2;

    M5.Display.fillRect(bx, bat_y, bw, bh, TFT_WHITE);
    M5.Display.setCursor(bx, bat_y);
    M5.Display.print(batt_buf);
    prev_batt = batt;
  }

  // Waiting until next refresh
  int wait = (60 - dt.time.seconds) % 60;
  if (wait == 0) wait = 60;
  esp_sleep_enable_timer_wakeup(wait * 1000000ULL);
  esp_light_sleep_start();  // <- light namiesto deep
}