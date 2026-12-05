// Full-panel drawing for the 2.06-inch AMOLED, in native rotated coordinates.
static void panelBox(lv_draw_ctx_t* ctx,int x,int y,int w,int h,uint32_t fill,uint32_t edge,int radius=8){
  lv_draw_rect_dsc_t d;lv_draw_rect_dsc_init(&d);d.radius=radius;d.bg_color=color(fill);d.border_color=color(edge);d.border_width=1;
  lv_area_t a{lv_coord_t(x),lv_coord_t(y),lv_coord_t(x+w-1),lv_coord_t(y+h-1)};lv_draw_rect(ctx,&d,&a);
}
static void panelText(lv_draw_ctx_t* ctx,const char* text,int x,int y,int w,const lv_font_t* font,uint32_t ink){
  lv_draw_label_dsc_t d;lv_draw_label_dsc_init(&d);d.color=color(ink);d.font=font;d.align=LV_TEXT_ALIGN_CENTER;
  lv_area_t a{lv_coord_t(x),lv_coord_t(y),lv_coord_t(x+w-1),lv_coord_t(y+font->line_height*2)};lv_draw_label(ctx,&d,&a,text,nullptr);
}
static void panelLogo(lv_draw_ctx_t* ctx,const lv_img_dsc_t* logo,int cx,int y,int zoom=256){
  if(!logo||!logo->data)return;
  // Indexed artwork uses its native pixels; LVGL cannot zoom indexed images.
  lv_draw_img_dsc_t d;lv_draw_img_dsc_init(&d);d.zoom=zoom;d.pivot={0,0};const int x=cx-int(logo->header.w)*zoom/512;
  lv_area_t a{lv_coord_t(x),lv_coord_t(y),lv_coord_t(x+logo->header.w-1),lv_coord_t(y+logo->header.h-1)};lv_draw_img(ctx,&d,&a,logo);
}
#ifdef LITE_RECT_RADAR
// Theme logo as a radar watermark. The 240 px artwork is tiny and indexed (LVGL cannot zoom it), so a
// 2x or 3x true-colour copy is built in PSRAM once per theme change, nearest-neighbour like the clock art.
static const lv_img_dsc_t* radarWatermark(unsigned theme){
  static unsigned built=~0u;static lv_img_dsc_t big;static uint8_t* pixels=nullptr;static const lv_img_dsc_t* result=nullptr;
  if(built==theme)return result;
  built=theme;result=nullptr;free(pixels);pixels=nullptr;
  const lv_img_dsc_t* src=radarLogo(theme);if(!src||!src->data||!src->header.w||!src->header.h)return nullptr;
  const unsigned w=src->header.w,h=src->header.h,largest=w>h?w:h;
  unsigned k=120/largest;if(k>3)k=3;
  result=src;if(k<2)return result;
  const auto cf=src->header.cf;const bool trueAlpha=cf==LV_IMG_CF_TRUE_COLOR_ALPHA;
  const unsigned bits=cf==LV_IMG_CF_INDEXED_1BIT?1:cf==LV_IMG_CF_INDEXED_2BIT?2:cf==LV_IMG_CF_INDEXED_4BIT?4:cf==LV_IMG_CF_INDEXED_8BIT?8:0;
  if(!trueAlpha&&!bits)return result;
  pixels=(uint8_t*)ps_malloc(size_t(w)*k*h*k*3);if(!pixels)return result;
  const uint8_t* data=(const uint8_t*)src->data;
  const unsigned palette=bits?(1u<<bits)*4:0,stride=bits?(w*bits+7)/8:0;
  for(unsigned y=0;y<h*k;++y)for(unsigned x=0;x<w*k;++x){
    const unsigned sx=x/k,sy=y/k;uint8_t* dst=pixels+(size_t(y)*w*k+x)*3;
    if(trueAlpha)memcpy(dst,data+(size_t(sy)*w+sx)*3,3);
    else{const unsigned bit=sx*bits,index=(data[palette+sy*stride+bit/8]>>(8-bits-bit%8))&((1u<<bits)-1);
      const uint8_t* rgba=data+index*4;lv_color_t pixel=lv_color_make(rgba[2],rgba[1],rgba[0]);memcpy(dst,&pixel,2);dst[2]=rgba[3];}
  }
  big={};big.header.cf=LV_IMG_CF_TRUE_COLOR_ALPHA;big.header.w=w*k;big.header.h=h*k;big.data_size=w*k*h*k*3;big.data=pixels;
  result=&big;return result;
}
#endif
static void rectangularRadarField(lv_draw_ctx_t* ctx,uint32_t now){
  const auto& p=radarPalette(radarTheme);const int w=lv_disp_get_hor_res(nullptr),h=lv_disp_get_ver_res(nullptr);
  panelBox(ctx,0,0,w,h,p.bottom,p.bottom,0);
  const auto b=dragon::rectangularRadarField(w,h);
  panelBox(ctx,b.x-6,b.y-6,b.w+12,b.h+12,p.top,p.ring);
#ifdef LITE_RECT_RADAR
  if(const auto* art=radarWatermark(radarTheme)){
    lv_draw_img_dsc_t d;lv_draw_img_dsc_init(&d);d.opa=LV_OPA_COVER;
    const int ax=b.x+(b.w-int(art->header.w))/2,ay=b.y+(b.h-int(art->header.h))/2;
    lv_area_t area{lv_coord_t(ax),lv_coord_t(ay),lv_coord_t(ax+art->header.w-1),lv_coord_t(ay+art->header.h-1)};lv_draw_img(ctx,&d,&area,art);
  }
#endif
  for(int i=1;i<6;++i){int x=b.x+i*b.w/6,y=b.y+i*b.h/6;line(ctx,x,b.y,x,b.y+b.h,p.grid,1,180);line(ctx,b.x,y,b.x+b.w,y,p.grid,1,180);}
#ifdef LITE_RECT_RADAR
  // Rotating sweep that runs out to the edge of the box, like the clock hands (true angles).
  {
    const int rcx=b.x+b.w/2,rcy=b.y+b.h/2;const float turn=(radarSweepAt%6000)/6000.f;
    for(int i=16;i>=0;--i){auto tip=dragon::rectangularRay(turn-i*.008f,rcx,rcy,b.w/2,b.h/2);line(ctx,rcx,rcy,tip.x,tip.y,p.sweep,i?1:2,i?(17-i)*9:220);}
  }
#else
  const int sweep=b.x+int((radarSweepAt%6000)*b.w/6000);
  const unsigned style=radarTheme==dragon::PersonalThemeId?personalTheme().sweep:0;
  if(style==2){for(int i=12;i>=0;--i)if(sweep-i*5>=b.x)disc(ctx,sweep-i*5,b.y+b.h/2,3,i?p.grid:p.sweep);}
  else{
    for(int i=18;i>=0;--i)if(sweep-i>=b.x)line(ctx,sweep-i,b.y,sweep-i,b.y+b.h,p.sweep,1,(19-i)*5);
    line(ctx,sweep,b.y,sweep,b.y+b.h,p.sweep,2,200);
    if(style==1){const int second=b.x+b.w-(sweep-b.x);line(ctx,second,b.y,second,b.y+b.h,personalTheme().secondary,2,200);}
  }
#endif
  const int cx=b.x+b.w/2,cy=b.y+b.h/2;
  line(ctx,cx-6,cy,cx+6,cy,p.text);line(ctx,cx,cy-6,cx,cy+6,p.text);
  (void)now;
}
