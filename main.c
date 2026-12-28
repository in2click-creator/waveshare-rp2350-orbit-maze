#include "bsp_st7701.h"
#include "pio_rgb.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include <math.h>
static uint16_t screen[480*480] __attribute__((aligned(4)));
static pio_rgb_info_t rgb={.width=480,.height=480,.transfer_size=38400,
 .framebuffer1=screen,.pclk_freq=12500000,.mode.enabled_transfer=false};
static bsp_display_info_t display={.width=480,.height=480,.brightness=85,.user_data=&rgb};
static int addr;
static bool readreg(uint8_t r,uint8_t *b,int n){
 return i2c_write_timeout_us(i2c1,addr,&r,1,true,3000)==1 &&
 i2c_read_timeout_us(i2c1,addr,b,n,false,3000)==n;
}
static bool wr(uint8_t r,uint8_t v){
 uint8_t b[]={r,v};return i2c_write_timeout_us(i2c1,addr,b,2,false,3000)==2;
}
static bool sample(float *x,float *y){
 uint8_t b[6];if(!readreg(0x35,b,6))return false;
 *x=(int16_t)(b[0]+256*b[1])/16384.f;
 *y=(int16_t)(b[2]+256*b[3])/16384.f;
 return true;
}
static bool calibrate(float *a,float *b){
 uint8_t id;
 for(addr=106;addr<=107;addr++)if(readreg(0,&id,1)&&id==5)break;
 if(addr>107)return false;
 wr(0x60,0xb0);sleep_ms(120);
 if(!wr(2,0x40)||!wr(3,5)||!wr(8,1))return false;
 sleep_ms(120);*a=*b=0;
 for(int i=0;i<64;i++){
 float x,y;if(!sample(&x,&y))return false;
 *a+=x/64;*b+=y/64;sleep_ms(12);}
 return true;
}
extern unsigned scanline(void);
static uint16_t bg=0x08c4,wall=0x56de;
static uint16_t blend(int c,float w){
 if(w>=1)return c;
 if(w<=0)return bg;
 int r=bg>>11,g=(bg>>5)&63,b=bg&31;
 return ((int)(r+((c>>11)-r)*w+.5f)<<11)|((int)(g+(((c>>5)&63)-g)*w+.5f)<<5)|(int)(b+((c&31)-b)*w+.5f);
}
static void field(uint16_t rim){
 for(int j=-240;j<240;j++)for(int i=-240;i<240;i++){
 int d=i*i+j*j;
 screen[(240+j)*480+240+i]=d>234*234?0:d<228*228?bg:blend(rim,2.5f-fabsf(sqrtf(d)-231));
 }}
#include "maze.h"
static void drawMaze(void){
 field(wall);
 for(int i=0;i<count;i++){
 Wall w=walls[i];
 int left=floorf(w.x+fminf(0,w.dx))-4,right=ceilf(w.x+fmaxf(0,w.dx))+4;
 int top=floorf(w.y+fminf(0,w.dy))-4,bottom=ceilf(w.y+fmaxf(0,w.dy))+4;
 for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
 float u=x,v=y,d=closest(w,&u,&v);
 if(d>12.25f)continue;
 uint16_t *q=&screen[(240+y)*480+240+x];
 uint16_t c=blend(wall,3.5f-sqrtf(d));
 if(c>*q)*q=c;
 }}
 for(int j=-34;j<=34;j++)for(int i=-34;i<=34;i++){
 float r=sqrtf(i*i+j*j);
 if(r<34.4f)screen[(240+j)*480+240+i]=blend(0xfd63,2.4f-fabsf(r-32));
 }}
static uint16_t saved[529];
static void ball(int x,int y,bool erase){
 int n=0;
 for(int j=-11;j<=11;j++)for(int i=-11;i<=11;i++){
 uint16_t *p=&screen[(240+y+j)*480+240+x+i];
 if(erase){*p=saved[n++];continue;}
 saved[n++]=*p;
 int d=i*i+j*j;if(d>131)continue;
 int l=70+9*sqrtf(fmaxf(0,121-d))-3*(i+j);
 if((i+4)*(i+4)+(j+5)*(j+5)<8)l=235;
 if(d<=110)*p=((l>>3)<<11)|(((l+10)>>2)<<5)|((l+20)>>3);
 else if(*p==bg)*p=blend(0x8492,11.5f-sqrtf(d));
 }}
static uint32_t stop;
static void ping(int hz,int ms){
 uint top=clock_get_hz(clk_sys)/16/hz;
 pwm_set_wrap(0,top-1);pwm_set_chan_level(0,0,top/2);
 pwm_set_enabled(0,true);stop=time_us_32()+ms*1000;
}
#include "arcade.h"
// Swap solid wall pixels only; leave the central clock and edge smoothing intact.
static void flashWalls(bool red){
 uint16_t src=red?wall:0xf800,dst=red?0xf800:wall;
 for(int y=0;y<480;y++)for(int x=0;x<480;x++){
 uint16_t *q=&screen[y*480+x];
 if(*q==src&&((x-240)*(x-240)+(y-240)*(y-240)>35*35))*q=dst;
 }
}
int main(void){
 bsp_display_interface_t *lcd;
 bsp_display_new_st7701(&lcd,&display);lcd->init();
 field(0xfd20);ball(0,0,false);
 gpio_set_function(0,GPIO_FUNC_PWM);pwm_set_clkdiv(0,16);
 i2c_init(i2c1,100000);
 for(int i=6;i<=7;i++){gpio_set_function(i,GPIO_FUNC_I2C);gpio_pull_up(i);}
 float a,b;
 while(!calibrate(&a,&b)){field(0xf800);ball(0,0,false);sleep_ms(600);}
 touchInit();
 field(0x47ff);logo(144,12);
 for(int i=0;i<82;i++){menuAudio();sleep_ms(10);}
 menu(false);
 seed=time_us_32()|1;
 static const uint16_t colors[][2]={{0x08c4,0x57ff},{0x1807,0xc45f},{0x0123,0x8fe9},{0x18a2,0xfea6},{0x1009,0xacff},{0x0104,0x57f6},{0x0107,0x86ff},{0x18a1,0xefaf}};
 for(;;){
 bg=colors[(level-1)%8][0];wall=colors[(level-1)%8][1];
 generate();
 retry:
 card("READY",wall);sleep_ms(800);drawMaze();
 int sec=level>=13?30:90-5*(level-1);
 uint32_t left=sec*1000000u,beat=0,next=left;
 hud(sec);
 float angle=STEP*((startCell&7)+.5f);
 ping(1450,45);
 float x=206*cosf(angle),y=206*sinf(angle),vx=0,vy=0,ax=0,ay=0;
 int px=lroundf(x),py=lroundf(y);ball(px,py,false);
 bool armed=true;uint32_t flash=0;
 uint32_t last=time_us_32();
 while(true){
 sleep_ms(9);uint32_t t=time_us_32();
 if(stop&&(int32_t)(t-stop)>=0){pwm_set_chan_level(0,0,0);stop=0;}
 uint32_t elapsed=t-last;last=t;
 if(elapsed>=left){
 quiet();card("TIME UP",0xfb49);label("TAP TO RETRY",320,5,wall);
 while(tap()<0)sleep_ms(12);
 goto retry;
 }
 left-=elapsed;
 if(flash&&left<=flash){ball(px,py,true);flashWalls(false);ball(px,py,false);flash=0;}
 int cur=(left+999999)/1000000;
 if(cur!=sec){
 sec=cur;ball(px,py,true);hud(sec);ball(px,py,false);
 if(sec<=10){quiet();ping(1600,88);}
 }
 if(tap()>=0){
 menu(true);
 if(!level){level=1;break;}
 drawMaze();flash=0;hud(sec);ball(px,py,false);last=time_us_32();continue;
 }
 if(sec>10&&left<=next){
 if(music&&!stop)tune(beat);
 beat++;next=left-(220000-10000*((level-1)%6));
 }
 float dt=fminf(.03f,elapsed*1e-6f);
 float u,v;if(!sample(&u,&v))continue;
 ax+=.25f*(b-v-ax);ay+=.25f*(u-a-ay);
 vx=(vx+dt*1700*(fabsf(ax)<.022f?0:ax))/(1+dt*1.65f);
 vy=(vy+dt*1700*(fabsf(ay)<.022f?0:ay))/(1+dt*1.65f);
 float s=advance(&x,&y,&vx,&vy,dt);
 if(newContact(&armed,x,y)){
 uint32_t cost=costs[difficulty]*1000000u;
 left=left>cost?left-cost:0;
 ball(px,py,true);
 if(!flash)flashWalls(true);
 flash=left>170000?left-170000:1;
 sec=(left+999999)/1000000;
 hud(sec);ball(px,py,false);
 if(sec<=10){quiet();if(sec)ping(1600,88);}
 else {quiet();ping(330,65);}
 if(!left){sleep_ms(120);continue;}
 }else if(sec>10&&s>95&&!stop)ping(650+(int)fminf(s*2,2000),20+(int)fminf(s*.06f,40));
 if(x*x+y*y<441){
 ball(px,py,true);ball(0,0,false);
 quiet();if(sec>10)for(int i=0;i<3;i++){ping(880+i*220,100);sleep_ms(100);}
 pwm_set_chan_level(0,0,0);card("CLEAR",wall);sleep_ms(850);level++;break;
 }
 int ix=lroundf(x),iy=lroundf(y);
 if(ix!=px||iy!=py){
 // Keep the scan at least 60 lines ahead of the first modified row.
 int top=240+(iy<py?iy:py)-17, bottom=240+(iy>py?iy:py)+17;
 uint32_t start=time_us_32();
 do {unsigned line=scanline();
 int gap=(top+480-(int)line)%480;
 if(gap>=60&&((int)line<top || (int)line>bottom+2))break;
 }while(time_us_32()-start<6000);
 ball(px,py,true);ball(ix,iy,false);px=ix;py=iy;}
 }}
}
