#include <M5Unified.h>

static constexpr uint_fast8_t MAX_TOUCH_POINTS = 5; // support up to 5 points
static const uint16_t POINT_COLORS[MAX_TOUCH_POINTS] = {
  TFT_CYAN, TFT_GREEN, TFT_YELLOW, TFT_ORANGE, TFT_MAGENTA
};

M5Canvas canvas(&M5.Display);
m5::touch_point_t touchPoints[MAX_TOUCH_POINTS];
m5::touch_point_t lastPoints[MAX_TOUCH_POINTS];
uint_fast8_t lastCount = 0;

bool touchChanged(const m5::touch_point_t* points, uint_fast8_t count)
{
  if (count != lastCount) return true;

  for (uint_fast8_t i = 0; i < count; ++i) {
    if (points[i].x != lastPoints[i].x ||
        points[i].y != lastPoints[i].y ||
        points[i].id != lastPoints[i].id) {
      return true;
    }
  }
  return false;
}

void saveTouchPoints(const m5::touch_point_t* points, uint_fast8_t count)
{
  lastCount = count;
  for (uint_fast8_t i = 0; i < count; ++i) {
    lastPoints[i] = points[i];
  }
}

void drawTouchScreen(const m5::touch_point_t* points, uint_fast8_t count)
{
  const int32_t w = canvas.width();

  canvas.fillSprite(TFT_WHITE);
  canvas.setTextDatum(top_center);
  canvas.setFont(&fonts::FreeSansBold18pt7b);
  canvas.setTextColor(TFT_BLACK, TFT_WHITE);
  canvas.drawString("CoreP4X Multi Touch", w / 2, 24);

  char countText[32];
  snprintf(countText, sizeof(countText), "Points: %u / %u",
           static_cast<unsigned>(count),
           static_cast<unsigned>(MAX_TOUCH_POINTS));
  canvas.setFont(&fonts::FreeSans12pt7b);
  canvas.setTextColor(count ? TFT_BLUE : TFT_DARKGREY, TFT_WHITE);
  canvas.drawString(countText, w / 2, 82);
  canvas.drawFastHLine(20, 116, w - 40, TFT_LIGHTGREY);

  if (count == 0) {
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_DARKGREY, TFT_WHITE);
    canvas.drawString("Touch with up to 5 fingers", w / 2, 220);
  }

  canvas.fillRoundRect(16, 326, w - 32, 138, 12, 0xE71C);
  canvas.drawRoundRect(16, 326, w - 32, 138, 12, TFT_LIGHTGREY);

  for (uint_fast8_t i = 0; i < MAX_TOUCH_POINTS; ++i) {
    char pointText[32];
    const bool active = i < count;
    if (active) {
      snprintf(pointText, sizeof(pointText), "P%u  X:%03d  Y:%03d",
               static_cast<unsigned>(i + 1), points[i].x, points[i].y);
    } else {
      snprintf(pointText, sizeof(pointText), "P%u  X:---  Y:---",
               static_cast<unsigned>(i + 1));
    }

    const int32_t x = (i < 3) ? 32 : (w / 2 + 12);
    const int32_t y = (i < 3) ? (344 + i * 40) : (344 + (i - 3) * 40);
    canvas.fillCircle(x + 6, y + 9, 5, active ? POINT_COLORS[i] : TFT_DARKGREY);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(active ? TFT_BLACK : TFT_DARKGREY, 0xE71C);
    canvas.drawString(pointText, x + 16, y);
  }

  for (uint_fast8_t i = 0; i < count; ++i) {
    char label[4];
    snprintf(label, sizeof(label), "P%u", static_cast<unsigned>(i + 1));
    canvas.fillCircle(points[i].x, points[i].y, 22, POINT_COLORS[i]);
    canvas.drawCircle(points[i].x, points[i].y, 24, TFT_BLACK);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_BLACK, POINT_COLORS[i]);
    canvas.drawString(label, points[i].x, points[i].y);
  }

  canvas.pushSprite(0, 0);
}

void setup()
{

  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);

  M5.Display.setBrightness(128);
  canvas.createSprite(M5.Display.width(), M5.Display.height());
  drawTouchScreen(touchPoints, 0);
}

void loop()
{
  M5.update();

  const uint_fast8_t count =
      M5.Display.getTouch(touchPoints, MAX_TOUCH_POINTS);

  if (touchChanged(touchPoints, count)) {
    drawTouchScreen(touchPoints, count);
    saveTouchPoints(touchPoints, count);

    Serial.printf("Touch points: %u\r\n", static_cast<unsigned>(count));
    for (uint_fast8_t i = 0; i < count; ++i) {
      Serial.printf("Point %u: X:%d Y:%d\r\n",
                    static_cast<unsigned>(i + 1),
                    touchPoints[i].x, touchPoints[i].y);
    }
  }

  delay(20);
}