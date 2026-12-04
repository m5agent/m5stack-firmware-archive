#include <M5Unified.h>

M5Canvas canvas(&M5.Display);

static const char* WEEK_DAYS[] = {
  "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
};

static void drawTime()
{
  if (!M5.Rtc.isEnabled()) return;

  const auto dt = M5.Rtc.getDateTime();

  char dateLine[40];
  char timeLine[24];
  snprintf(dateLine, sizeof(dateLine), "%04d/%02d/%02d  %s",
           dt.date.year, dt.date.month, dt.date.date,
           WEEK_DAYS[(dt.date.weekDay + 7) % 7]);
  snprintf(timeLine, sizeof(timeLine), "%02d:%02d:%02d",
           dt.time.hours, dt.time.minutes, dt.time.seconds);

  canvas.fillSprite(TFT_BLACK);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(TFT_WHITE, TFT_BLACK);

  canvas.setFont(&fonts::FreeSansBold18pt7b);
  canvas.drawString("RX8130CE RTC", 240, 64);

  canvas.setFont(&fonts::FreeSans18pt7b);
  canvas.drawString(dateLine, 240, 188);

  canvas.setFont(&fonts::FreeSansBold24pt7b);
  canvas.setTextSize(1.2f);
  canvas.drawString(timeLine, 240, 282);
  canvas.setTextSize(1.0f);

  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.drawString("Tap screen to set demo time", 240, 420);
  canvas.pushSprite(0, 0);
}

static void setDemoTime()
{
  M5.Rtc.setDateTime({{2026, 11, 4}, {12, 34, 56}});
  Serial.println("RTC time set to 2026/11/04 12:34:56");
}

void setup()
{

  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);

  M5.Display.setRotation(0);

  for (int i = 0; i < 5 && !M5.Rtc.isEnabled(); ++i) {
    delay(200);
    M5.Rtc.begin(&M5.In_I2C, M5.getBoard());
  }

  M5.Display.setBrightness(128);
  canvas.createSprite(M5.Display.width(), M5.Display.height());

  if (!M5.Rtc.isEnabled()) {
    canvas.fillSprite(TFT_BLACK);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_RED, TFT_BLACK);
    canvas.setFont(&fonts::FreeSansBold18pt7b);
    canvas.drawString("RTC not found", 240, 240);
    canvas.pushSprite(0, 0);
    Serial.println("RTC not found");
    return;
  }

  if (M5.Rtc.getDateTime().date.year < 2025) setDemoTime();
  drawTime();
}

void loop()
{
  M5.update();

  if (M5.Touch.getDetail().wasClicked()) setDemoTime();

  static uint32_t lastRefresh = 0;
  const uint32_t now = millis();
  if (now - lastRefresh >= 500) {
    lastRefresh = now;
    drawTime();
  }

  delay(20);
}
