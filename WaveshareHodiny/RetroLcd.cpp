#include "AlarmStatusIcon.h"
#include "RetroLcd.h"
#include "ClockFonts.h"
#include "ClockTimeFormat.h"
#include "RetroLcdFormat.h"
#include "RetroLcdGeometry.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace {
lv_obj_t *face = nullptr;
lv_coord_t parentRadiusBeforeLcd = 0;
bool parentClipBeforeLcd = false;
tm clockTime = {};
bool timeAvailable = false;
bool use12HourFormat = false;
bool fixedWeekday = false;
uint8_t dateFormat = 0;
bool showLeadingHourZero = true;
bool english = false, night = false, wifi = false, web = false, ha = false, alarmEnabled = false, alarmSkipVisible = false;
char names[2][CLOCK_METRIC_NAME_LENGTH] = {};
char units[2][CLOCK_METRIC_SUFFIX_LENGTH] = {};
char numbers[2][32] = {"--", "--"};
uint8_t digitPlaces[2] = {3, 4};
bool extraMinusValues[2] = {false, false};
bool weatherSlots[2] = {false, false};
const lv_img_dsc_t *weatherImage = nullptr;
const lv_img_dsc_t *rasterizedWeatherImage = nullptr;
uint8_t weatherMatrix[26 * 26 / 8 + 1] = {};
bool weatherRaster = true;
constexpr uint8_t weatherPixelSize = 3;
constexpr int weatherGridSize() { return 26; }

void rasterizeWeather(const lv_img_dsc_t *icon) {
  std::memset(weatherMatrix, 0, sizeof(weatherMatrix));
  if (!icon || !icon->header.w || !icon->header.h) return;
  const int count = weatherGridSize();
  // Exact area coverage: fractional boundary pixels contribute proportionally.
  // Keep boundaries as integers in units of 1 / denominator source pixels,
  // avoiding directional bias from rounding each sampling cell separately.
  const int denominator = 32 * count;
  for (int y = 0; y < count; ++y) {
    const int top = (3 * count + y * 26) * icon->header.h;
    const int bottom = (3 * count + (y + 1) * 26) * icon->header.h;
    for (int x = 0; x < count; ++x) {
      const int left = (3 * count + x * 26) * icon->header.w;
      const int right = (3 * count + (x + 1) * 26) * icon->header.w;
      uint64_t alpha = 0;
      for (int sy = top / denominator; sy < (bottom + denominator - 1) / denominator; ++sy) {
        const int overlapY = std::min(bottom, (sy + 1) * denominator) - std::max(top, sy * denominator);
        for (int sx = left / denominator; sx < (right + denominator - 1) / denominator; ++sx) {
          const int overlapX = std::min(right, (sx + 1) * denominator) - std::max(left, sx * denominator);
          alpha += static_cast<uint64_t>(lv_img_buf_get_px_alpha(icon, sx, sy)) * overlapX * overlapY;
        }
      }
      const uint64_t area = static_cast<uint64_t>(right - left) * (bottom - top);
      if (alpha >= area * 64) {
        const int bit = y * count + x;
        weatherMatrix[bit / 8] |= 1U << (bit % 8);
      }
    }
  }
}

uint8_t ghostOpacity = 5;
float progress = NAN;
bool progressEnabled = false;
uint8_t progressSegments = 10;
char progressText[160] = {};
uint32_t backgroundColor = 0xB7C1A5, foregroundColor = 0x20261C;

lv_color_t ink() { return lv_color_hex(night ? 0xC34436 : foregroundColor); }
lv_color_t background() { return lv_color_hex(night ? 0x080A08 : backgroundColor); }
lv_color_t ghost(bool subtle = false) {
  // Stejný jemný kontrast pro světlé i tmavé uživatelské pozadí.
  const unsigned opacity = (ghostOpacity * 255U + 50U) / 100U;
  return lv_color_mix(ink(), background(), subtle ? (opacity * 5U + 7U) / 14U : opacity);
}

void invalidate(int x, int y, int w, int h) {
  if (!face) return;
  lv_area_t area;
  lv_obj_get_coords(face, &area);
  area.x1 += x;
  area.y1 += y;
  area.x2 = area.x1 + w - 1;
  area.y2 = area.y1 + h - 1;
  lv_obj_invalidate_area(face, &area);
}

struct Painter {
  lv_draw_ctx_t *ctx;
  int ox, oy;

  void rect(int x, int y, int w, int h, lv_color_t color) {
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = color;
    lv_area_t area = {static_cast<lv_coord_t>(ox+x), static_cast<lv_coord_t>(oy+y),
                     static_cast<lv_coord_t>(ox+x+w-1), static_cast<lv_coord_t>(oy+y+h-1)};
    lv_draw_rect(ctx, &d, &area);
  }

  void label(const char *text, int x, int y, int w, const lv_font_t *font,
             lv_color_t color, lv_text_align_t align = LV_TEXT_ALIGN_CENTER) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font = font;
    d.color = color;
    d.align = align;
    lv_area_t area = {static_cast<lv_coord_t>(ox+x),static_cast<lv_coord_t>(oy+y),
                     static_cast<lv_coord_t>(ox+x+w-1),static_cast<lv_coord_t>(oy+y+font->line_height-1)};
    // Jeden řádek, dlouhé vlastní názvy jsou oříznuté na šířku slotu.
    lv_area_t clip;
    if (!_lv_area_intersect(&clip,ctx->clip_area,&area)) return;
    const lv_area_t *old = ctx->clip_area;
    ctx->clip_area = &clip;
    d.flag = LV_TEXT_FLAG_EXPAND;
    lv_draw_label(ctx,&d,&area,text,nullptr);
    ctx->clip_area = old;
  }

  void digit(char c, int x, int y, int w, int h, bool alphabet=false, bool solid=false) {
    static const uint8_t digits[] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    uint16_t mask = c>='0' && c<='9' ? digits[c-'0'] : c=='-' ? 0x40 : 0;
    // A B C D E F G1 G2 H I J K L M; diagonály a středové svislice.
    if (alphabet) {
      switch(c) {
        case 'A': mask=0xF7; break;
        case 'B': mask=0x128F; break;
        case 'C': mask=0x39; break;
        case 'D': mask=0x120F; break;
        case 'E': mask=0xF9; break;
        case 'F': mask=0xF1; break;
        case 'G': mask=0xBD; break;
        case 'H': mask=0xF6; break;
        case 'I': mask=0x1209; break;
        case 'K': mask=0xC30; break;
        case 'L': mask=0x38; break;
        case 'M': mask=0x536; break;
        case 'N': mask=0x936; break;
        case 'O': mask=0x3F; break;
        case 'P': mask=0xF3; break;
        case 'R': mask=0x8F3; break;
        case 'S': mask=0xED; break;
        case 'T': mask=0x1201; break;
        case 'U': mask=0x3E; break;
        case 'V': mask=0x2430; break;
        case 'W': mask=0x2836; break;
        case 'Y': mask=0x1500; break;
      }
    }
    // On solid small text, inactive diagonals must not erase lit middle strokes.
    for(int pass=0;pass<(solid?2:1);++pass) for(int i=0;i<(alphabet?14:7);++i) {
      const bool active = mask&(1U<<i);
      if(solid && active != (pass==1)) continue;
      const lv_color_t color = active ? ink() : ghost(alphabet || h <= 32);
      retro_lcd_geometry::segment(w,h,alphabet,i,[&](int sx,int sy,int length,uint8_t coverage) {
        rect(x+sx,y+sy,length,1,lv_color_mix(color,background(),coverage));
      },solid);
    }
  }

  bool dateSeparator(int position) {
    return dateFormat % 7 >= 5 ? (position == 4 || position == 7) : (position == 2 || position == 5);
  }

  static bool narrowSymbol(char c) {
    return c == '.' || c == ',' || c == ':';
  }

  int width(const char *text,int w,int gap,bool dateSymbols=false) {
    int total=0;
    for (const char *c = text; *c; ++c) {
      int symbolWidth = w;
      if (narrowSymbol(*c)) symbolWidth = std::max(4, w / 3);
      else if (dateSymbols && dateSeparator(c - text) && (*c == '-' || *c == '/'))
        symbolWidth = std::max(5, w / 2);
      total += symbolWidth + gap;
    }
    return std::max(0,total-gap);
  }

  void text(const char *value,int x,int y,int w,int h,int gap,bool alphabet=false,bool solid=false,bool dateSymbols=false) {
    lv_area_t bounds={static_cast<lv_coord_t>(ox+x),static_cast<lv_coord_t>(oy+y),
                     static_cast<lv_coord_t>(ox+x+width(value,w,gap,dateSymbols)),static_cast<lv_coord_t>(oy+y+h)};
    lv_area_t clip;
    if(!_lv_area_intersect(&clip,ctx->clip_area,&bounds)) return;
    for(const char *c=value;*c;++c) {
      int cw=w;
      if(dateSymbols && dateSeparator(c-value) && (*c=='-' || *c=='/')) {
        cw=std::max(5,w/2);
        if(*c=='-') rect(x,y+h/2,cw,2,ink());
        else {
          const int length=h/2;
          for(int row=0;row<length;++row)
            rect(x+cw-2-row*(cw-2)/(length-1),y+h/4+row,2,1,ink());
        }
      } else if(narrowSymbol(*c)) {
        cw=std::max(4,w/3);
        int s=std::max(3,h/12);
        if(*c==':') {
          rect(x+(cw-s)/2,y+h/3-s/2,s,s,ink());
          rect(x+(cw-s)/2,y+2*h/3-s/2,s,s,ink());
        } else if (*c == ',') {
          // Keep the tail inside the digit box, even at the narrowest size.
          const int left = x + (cw - s + 1) / 2;
          rect(left, y + h - 2*s, s, s, ink());
          rect(left + 1, y + h - s, s - 1, 1, ink());
          rect(left, y + h - s + 1, s - 1, 1, ink());
          rect(left - 1, y + h - 1, s - 1, 1, ink());
        } else rect(x+(cw-s)/2,y+h-s,s,s,ink());
      } else digit(*c,x,y,w,h,alphabet,solid);
      x+=cw+gap;
    }
  }
};

void draw(lv_event_t *event) {
  lv_area_t area;
  lv_obj_get_coords(face,&area);
  Painter p{lv_event_get_draw_ctx(event),area.x1,area.y1};
  char day[10];
  retroLcdFormatWeekday(day,sizeof(day),timeAvailable ? clockTime.tm_wday : -1,english,fixedWeekday);
  p.text(day,(480-p.width(day,18,6))/2,57,18,30,6,true,true);
  char date[16]="--.--.----", time[8]="--:--", seconds[4]="--";
  retroLcdFormatDate(date,sizeof(date),clockTime.tm_mday,clockTime.tm_mon+1,clockTime.tm_year+1900,dateFormat,timeAvailable);
  if(timeAvailable) {
    snprintf(time,sizeof(time),showLeadingHourZero ? "%02d:%02d" : "%2d:%02d",clockDisplayHour(clockTime.tm_hour,use12HourFormat),clockTime.tm_min);
    snprintf(seconds,sizeof(seconds),"%02d",clockTime.tm_sec);
  }
  p.text(date,(480-p.width(date,16,5,true))/2,106,16,29,5,false,true,true);
  p.text(time,50,154,60,112,12);
  p.text(seconds,372,216,27,50,7);
  if (use12HourFormat && timeAvailable) p.text(clockTimePeriod(clockTime.tm_hour),380,169,18,32,8,true);
  p.rect(38,278,404,1,ink());
  p.rect(240,291,1,69,ink());
  for(int i=0;i<2;++i) {
    const int center=i?339:141;
    p.label(weatherSlots[i] ? "" : names[i],center-88,289,176,&clock_czech_16,ink());
    if (weatherSlots[i]) {
      const int count = weatherGridSize();
      const int pitch = weatherPixelSize + 1;
      const int extent = count * pitch - 1;
      const int left = center - extent / 2;
      const int top = 280 + (103 - extent) / 2;
      for (int row = 0; row < count; ++row) {
        for (int column = 0; column < count; ++column) {
          const int bit = row * count + column;
          const bool active = weatherMatrix[bit / 8] & (1U << (bit % 8));
          if (active || weatherRaster)
            p.rect(left + column * pitch, top + row * pitch, weatherPixelSize, weatherPixelSize, active ? ink() : ghost());
        }
      }
      continue;
    }
    int w=24,h=46,gap=5;
    lv_point_t unitSize;
    lv_txt_get_size(&unitSize,units[i],&clock_unit_24,0,0,200,LV_TEXT_FLAG_EXPAND);
    const int unitWidth=std::min(112,static_cast<int>(unitSize.x));
    while(w>10 && p.width(numbers[i],w,gap)+w+4+unitWidth+6>182) { --w; h-=2; }
    while(gap>1 && p.width(numbers[i],w,gap)+w+4+unitWidth+6>182) --gap;
    const int numberWidth=p.width(numbers[i],w,gap);
    const int signWidth = w;
    const int left=center-(signWidth+4+numberWidth+unitWidth+(unitWidth?6:0))/2;
    const int numberLeft=left+signWidth+4;
    if (extraMinusValues[i]) {
      retro_lcd_geometry::segment(signWidth,h,false,6,[&](int sx,int sy,int length,uint8_t coverage) {
        p.rect(left+sx,315+46-h+sy,length,1,lv_color_mix(ink(),background(),coverage));
      });
    }
    p.text(numbers[i],numberLeft,315+46-h,w,h,gap);
    if(unitWidth) p.label(units[i],numberLeft+numberWidth+6,338,unitWidth,&clock_unit_24,ink());
  }
  if (progressEnabled) {
    const int filled = std::isfinite(progress) ? static_cast<int>(std::round(progress * progressSegments / 100.0f)) : 0;
    const int gap = std::max(1, std::min(5, 50 / static_cast<int>(progressSegments)));
    // Whole-pixel widths keep every segment and gap identical. Center the remainder.
    const int segmentWidth = (265 - gap * (progressSegments - 1)) / progressSegments;
    const int totalWidth = segmentWidth * progressSegments + gap * (progressSegments - 1);
    const int left = 108 + (265 - totalWidth) / 2;
    for (int i = 0; i < progressSegments; ++i) {
      p.rect(left + i * (segmentWidth + gap), 386, segmentWidth, 22, i < filled ? ink() : ghost());
    }
    p.label(progressText,97,416,286,&clock_czech_16,ink());
  }
  const int statusCount = 2 + (web ? 1 : 0) + (alarmEnabled ? 1 : 0);
  int statusX = 240 - ((statusCount - 1) * 36 + 24) / 2;
  p.label(LV_SYMBOL_WIFI,statusX,445,24,&lv_font_montserrat_16,wifi?ink():ghost());
  statusX += 36;
  if(web) { p.label(LV_SYMBOL_SETTINGS,statusX,445,24,&lv_font_montserrat_16,ink()); statusX += 36; }
  p.label(LV_SYMBOL_HOME,statusX,445,24,&lv_font_montserrat_16,ha?ink():ghost());
  statusX += 36;
  if(alarmEnabled) {
    if(alarmSkipVisible)
      drawSkippedAlarmIcon(p.ctx, p.ox+statusX+3, p.oy+444, ink(), background());
    else
      p.label(LV_SYMBOL_BELL,statusX,445,24,&lv_font_montserrat_16,ink());
  }
}
}

bool retroLcdEnabled() { return face!=nullptr; }

void retroLcdSetDigitPlaces(uint8_t a, uint8_t b) {
  digitPlaces[0]=std::max(1, std::min(4,static_cast<int>(a)));
  digitPlaces[1]=std::max(1, std::min(4,static_cast<int>(b)));
}

void retroLcdSetGhostOpacity(uint8_t percent) {
  percent = std::min<uint8_t>(percent, 50);
  if (ghostOpacity == percent) return;
  ghostOpacity = percent;
  if (face) lv_obj_invalidate(face);
}

void retroLcdSetColors(uint32_t bg, uint32_t fg) {
  bg &= 0xFFFFFF; fg &= 0xFFFFFF;
  if (backgroundColor == bg && foregroundColor == fg) return;
  backgroundColor = bg; foregroundColor = fg;
  if (face) { lv_obj_set_style_bg_color(face, background(), 0); lv_obj_invalidate(face); }
}

void retroLcdRaise() {
  if(!face) return;
  lv_obj_set_pos(lv_obj_get_parent(face),0,0);
  lv_obj_move_foreground(face);
}

void retroLcdEnable(lv_obj_t *parent,bool enabled) {
  if(enabled==retroLcdEnabled()) return;
  if(!enabled) {
    lv_obj_t *content = lv_obj_get_parent(face);
    lv_obj_del(face); face=nullptr;
    lv_obj_set_style_radius(content,parentRadiusBeforeLcd,0);
    lv_obj_set_style_clip_corner(content,parentClipBeforeLcd,0);
    return;
  }
  // Clip all underlying labels too, so square transition snapshots have clean
  // corners outside the LCD. Restore the original container style on exit.
  parentRadiusBeforeLcd = lv_obj_get_style_radius(parent,LV_PART_MAIN);
  parentClipBeforeLcd = lv_obj_get_style_clip_corner(parent,LV_PART_MAIN);
  lv_obj_set_style_radius(parent,LV_RADIUS_CIRCLE,0);
  lv_obj_set_style_clip_corner(parent,true,0);
  face=lv_obj_create(parent);
  lv_obj_remove_style_all(face);
  lv_obj_set_size(face,480,480);
  lv_obj_set_pos(face,0,0);
  lv_obj_set_style_radius(face,LV_RADIUS_CIRCLE,0);
  lv_obj_set_style_bg_color(face,background(),0);
  lv_obj_set_style_bg_opa(face,LV_OPA_COVER,0);
  lv_obj_clear_flag(face,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(face,draw,LV_EVENT_DRAW_MAIN,nullptr);
}

void retroLcdSetWeatherStyle(bool raster) {
  if (weatherRaster == raster) return;
  weatherRaster = raster;
  if (face) lv_obj_invalidate(face);
}

void retroLcdSetWeather(bool left, bool right, const lv_img_dsc_t *icon) {
  if (weatherSlots[0] == left && weatherSlots[1] == right && weatherImage == icon) return;
  if (rasterizedWeatherImage != icon) {
    rasterizeWeather(icon);
    rasterizedWeatherImage = icon;
  }
  weatherSlots[0] = left;
  weatherSlots[1] = right;
  weatherImage = icon;
  if (face) lv_obj_invalidate(face);
}

void retroLcdSetProgress(const ClockMetricConfig *config, float value, float minimum, float maximum, uint8_t segments) {
  segments = std::max<uint8_t>(5, std::min<uint8_t>(50, segments));
  const bool enabled = config != nullptr;
  const float next = enabled ? retroLcdProgressPercent(value, minimum, maximum) : NAN;
  char label[160] = {};
  if (enabled) {
    if (config->suffix[0]) snprintf(label, sizeof(label), "%s (%s)%s", config->name, config->suffix, std::isfinite(value) ? "" : "  --");
    else snprintf(label, sizeof(label), "%s%s", config->name, std::isfinite(value) ? "" : "  --");
  }
  if (segments != progressSegments || enabled != progressEnabled || strcmp(label, progressText) ||
      std::isfinite(next) != std::isfinite(progress) || (std::isfinite(next) && next != progress)) {
    progressEnabled = enabled;
    progressSegments = segments;
    progress = next;
    strlcpy(progressText, label, sizeof(progressText));
    invalidate(97,380,286,54);
  }
}

void retroLcdSetLeadingHourZero(bool enabled) {
  if (showLeadingHourZero == enabled) return;
  showLeadingHourZero = enabled;
  invalidate(43,138,320,133);
}

void retroLcdSetDateStyle(uint8_t format) {
  if (format > 13) format = 0;
  if (dateFormat == format) return;
  dateFormat = format;
  invalidate(65,100,350,42);
}

void retroLcdSetFixedWeekday(bool enabled) {
  if (fixedWeekday == enabled) return;
  fixedWeekday = enabled;
  invalidate(65,50,350,42);
}

void retroLcdSet12HourFormat(bool enabled) {
  if (use12HourFormat == enabled) return;
  use12HourFormat = enabled;
  if (face) lv_obj_invalidate(face);
}

void retroLcdSetTime(const tm &value) {
  if(!timeAvailable || value.tm_yday!=clockTime.tm_yday || value.tm_year!=clockTime.tm_year)
    invalidate(65,50,350,92);
  if(!timeAvailable || value.tm_hour!=clockTime.tm_hour || value.tm_min!=clockTime.tm_min)
    invalidate(43,138,320,133);
  if(!timeAvailable || value.tm_hour!=clockTime.tm_hour) invalidate(377,164,50,42);
  if(!timeAvailable || value.tm_sec!=clockTime.tm_sec) invalidate(367,185,73,85);
  clockTime=value;
  timeAvailable=true;
}

void retroLcdUpdate(const ClockValues &values,const ClockMetricConfig &a,
                    const ClockMetricConfig &b,char separator,bool useEnglish,bool useNight,
                    bool connected,bool webActive,bool alarmActive,bool skipActive) {
  if(english!=useEnglish || night!=useNight) {
    english=useEnglish; night=useNight;
    if(face) { lv_obj_set_style_bg_color(face,background(),0); lv_obj_invalidate(face); }
  }
  if(wifi!=connected || web!=webActive || alarmEnabled!=alarmActive || alarmSkipVisible!=skipActive || ha!=values.homeAssistantOnline) {
    wifi=connected; web=webActive; alarmEnabled=alarmActive; alarmSkipVisible=skipActive; ha=values.homeAssistantOnline;
    invalidate(160,440,170,24);
  }
  const ClockMetricConfig *configs[]={&a,&b};
  const float numbersIn[]={values.metrics[CLOCK_METRIC_A].value, values.metrics[CLOCK_METRIC_B].value};
  bool changed=false;
  for(int i=0;i<2;++i) {
    char formatted[32];
    bool extraMinus = false;
    retroLcdFormatValue(formatted, sizeof(formatted), numbersIn[i], digitPlaces[i],
                        configs[i]->decimals, &extraMinus, separator);
    if(extraMinusValues[i]!=extraMinus || strcmp(numbers[i],formatted) || strcmp(names[i],configs[i]->name) || strcmp(units[i],configs[i]->suffix)) {
      extraMinusValues[i]=extraMinus;
      strlcpy(numbers[i],formatted,sizeof(numbers[i]));
      strlcpy(names[i],configs[i]->name,sizeof(names[i]));
      strlcpy(units[i],configs[i]->suffix,sizeof(units[i]));
      changed=true;
    }
  }
  if (changed) invalidate(48,285,386,151);
}
