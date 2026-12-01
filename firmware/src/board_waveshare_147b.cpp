// Waveshare ESP32-S3-LCD-1.47B: ST7789 172x320 portrait, no touch, BOOT button on GPIO 0.
// Pins and the 34 px column offset were verified with the hello147b screen test.
// FIRST BOOT TARGET: the radar draws in a 172x172 square at the top of the portrait screen.
#ifdef BOARD_WAVESHARE_147B
#include "app.h"
#include <TFT_eSPI.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include "lite_button.h"
static TFT_eSPI lcd;
static lv_disp_draw_buf_t drawBuffer;
static lv_disp_drv_t displayDriver;
static dragon::LiteButton themeButton;
extern void liteButtonEvent(dragon::LitePress);
void boardBegin(){pinMode(BTN_PIN,INPUT_PULLUP);}
void boardLoop(){auto event=themeButton.update(digitalRead(BTN_PIN)==LOW,millis());if(event!=dragon::LitePress::None)liteButtonEvent(event);}
void set_brightness(uint8_t){digitalWrite(LITE_BACKLIGHT,HIGH);}
void scr_lvgl_init(){
  Serial.println("LCD147B_DISPLAY begin");Serial.flush();
  pinMode(LITE_BACKLIGHT,OUTPUT);digitalWrite(LITE_BACKLIGHT,LOW);
  lcd.begin();
  lcd.setRotation(0);
  // The panel's memory is 240 wide; this 172 wide glass starts 34 columns in.
  lcd.startWrite();lcd.setAddrWindow(LCD_147B_OFFSET_X,0,SCREEN_RES,LCD_147B_HEIGHT);
  lcd.pushBlock(TFT_BLACK,uint32_t(SCREEN_RES)*LCD_147B_HEIGHT);lcd.endWrite();
  Serial.println("LCD147B_DISPLAY cleared");Serial.flush();
  lv_init();
  // 172 x 24 rows of internal RAM per tile, like the other Lite boards.
  auto* pixels=(lv_color_t*)heap_caps_malloc(SCREEN_RES*24*sizeof(lv_color_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  if(!pixels){Serial.println("FATAL 1.47B display allocation");abort();}
  lv_disp_draw_buf_init(&drawBuffer,pixels,nullptr,SCREEN_RES*24);
  lv_disp_drv_init(&displayDriver);displayDriver.hor_res=SCREEN_RES;displayDriver.ver_res=LCD_147B_HEIGHT;displayDriver.draw_buf=&drawBuffer;
  displayDriver.flush_cb=[](lv_disp_drv_t* driver,const lv_area_t* area,lv_color_t* pixels){
    const int w=area->x2-area->x1+1,h=area->y2-area->y1+1;
    lcd.startWrite();lcd.setAddrWindow(area->x1+LCD_147B_OFFSET_X,area->y1,w,h);
    lcd.pushColors(reinterpret_cast<uint16_t*>(pixels),size_t(w)*h,false);
    lcd.endWrite();lv_disp_flush_ready(driver);
  };
  lv_disp_drv_register(&displayDriver);set_brightness(100);
  Serial.println("BOARD LCD147B ST7789=172x320 PSRAM=OPI8MB touch=0 audio=0 brightness=100");
}
// No calibrated fuel gauge. Never present USB/ADC voltage as battery percent.
int batteryPercent(){return -1;}
bool batteryCharging(){return false;}
#endif
