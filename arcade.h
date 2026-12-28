#include <stdio.h>
static void touchInit(void){
 gpio_init(16);gpio_set_dir(16,GPIO_OUT);gpio_put(16,0);
 gpio_init(17);gpio_pull_up(17);sleep_ms(20);gpio_put(16,1);sleep_ms(150);
 int prev=addr;addr=0x15;wr(0x15,1);sleep_ms(100);wr(0xfe,255);wr(0,0);addr=prev;
}
// Require a clean release before another tap.
static int tapX;
static int tap(void){
 static bool held;static int up;
 uint8_t data[6];int prev=addr;addr=0x15;
 bool ok=readreg(1,data,6);addr=prev;
 if(!ok)return -1;
 if(!(data[1]&15)){if(up<4)up++;if(up>=4)held=false;return -1;}
 up=0;if(held)return -1;held=true;tapX=((data[2]&15)<<8)|data[3];
 return ((data[4]&15)<<8)|data[5];
}
static void box(int x,int y,int w,int h,uint16_t c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)screen[j*480+i]=c;
}
static void labelAt(int center,const char *s,int y,int z,int col){
 static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
 static const char *glyph[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717",
 "25755","65656","74447","65556","74647","74644","74557","55755","72227","11152","55655","44447","57755","57775","75557","75744","75573","75655","74717","72222","55557","55552","55775","55255","55222","71247"};
 int len=0;while(s[len])len++;
 int x=center-(4*len-1)*z/2;
 for(;*s;s++,x+=4*z)for(int k=0;keys[k];k++)if(*s==keys[k])
 for(int j=0;j<5;j++)for(int i=0;i<3;i++)
 if((glyph[k][j]-'0')&(4>>i))box(x+i*z,y+j*z,z,z,col);
}
static void label(const char *s,int y,int z,int col){labelAt(240,s,y,z,col);}
static unsigned level=1;
static bool music=true;
static void quiet(void){pwm_set_chan_level(0,0,0);stop=0;}
static void card(const char *title,int col){
 field(col);label(title,155,8,col);
 char buf[24];snprintf(buf,sizeof buf,"LEVEL %02u",level);
 label(buf,245,6,0xffff);
}
static unsigned difficulty;
static const unsigned costs[]={1,5,10};
static void logo(int y,int z){
 // ORBIT / MAZE, 5 by 7 pixels per letter.
 static const uint8_t g[][7]={
 {14,17,17,17,17,17,14},{30,17,17,30,20,18,17},
 {30,17,17,30,17,17,30},{31,4,4,4,4,4,31},{31,4,4,4,4,4,4},
 {17,27,21,21,17,17,17},{14,17,17,31,17,17,17},
 {31,1,2,4,8,16,31},{31,16,16,30,16,16,31}};
 for(int k=0;k<9;k++){
 int x=240-(k<5?29:23)*z/2+(k<5?k:k-5)*6*z;
 for(int j=0;j<7;j++)for(int i=0;i<5;i++)
 if(g[k][j]&(16>>i))box(x+i*z,y+(j+(k<5?0:9))*z,z,z,k<5?0x57ff:0xfde5);
 }}
static void menuAudio(void){
 static const int melody[]={392,494,587,0,784,740,587,494,440,523,659,0,587,0,494,0,
 392,494,587,784,988,0,880,784,659,587,494,440,392,0,0,0};
 static unsigned beat;
 static uint32_t last;
 uint32_t now=time_us_32();
 if(stop&&(int32_t)(now-stop)>=0)quiet();
 if(!music||stop||(beat&&now-last<165000))return;
 int hz=melody[beat++%32];last=now;
 if(hz){ping(hz,112);pwm_set_chan_level(0,0,clock_get_hz(clk_sys)/16/hz/16);}
}
static void clickMenu(void){
 quiet();ping(1760,36);sleep_ms(36);quiet();
}
static void modeLabel(void){
 static const char *names[]={"EASY","NORMAL","HARD"};
 box(155,353,170,42,0x1928);
 label(names[difficulty],359,6,0x87ff);
}
static void musicLabel(void){
 box(131,290,218,46,0x1928);
 label(music?"MUSIC ON":"MUSIC OFF",301,5,0xff67);
}
static void menu(bool pause){
 quiet();field(0x475f);logo(64,8);
 if(pause){
 box(38,219,194,56,0x1928);box(248,219,194,56,0x1b50);
 labelAt(135,"NEW GAME",235,5,0xffff);
 labelAt(345,"CONTINUE",235,5,0xffff);
 }else{
 box(108,219,264,56,0x1b50);
 label("NEW GAME",232,6,0xffff);
 }
 musicLabel();modeLabel();
 for(;;){
 menuAudio();sleep_ms(10);int y=tap();if(y<0)continue;
 if(y>=283&&y<345&&tapX>=120&&tapX<360){
 music=!music;clickMenu();musicLabel();continue;}
 if(y>=345&&y<407&&tapX>=142&&tapX<338){
 difficulty=(difficulty+1)%3;clickMenu();modeLabel();continue;}
 if(y<213||y>=283)continue;
 if(!pause){if(tapX<108||tapX>=372)continue;}
 else if(tapX>=38&&tapX<232)level=0;
 else if(tapX<248||tapX>=442)continue;
 clickMenu();return;
 }}
static void hud(int sec){
 char buf[24];box(222,219,36,15,bg);box(226,240,28,20,bg);
 snprintf(buf,sizeof buf,"L%02u",level);
 label(buf,219,level<100?3:1,0xffff);
 snprintf(buf,sizeof buf,"%02d",sec);
 label(buf,240,4,sec<=10?0xfaeb:0xff67);
}
static void tune(unsigned beat){
 static const int notes[]={262,294,330,392,440,523,587,659,784,880,1047};
 static const char *motifs[]={"024 542 302 1 4 ","432 1 3 024 2 0 ","051 240 3 152 4 ","203 5 4 120 3 1 ","402 13  502 4 2 ","0 354 2 1 420 3 "};
 unsigned n=level-1;
 char c=motifs[n%6][beat%16];
 if(c!=' '){
 int hz=notes[c-'0'+((n/6+beat/16)%3)];
 uint top=clock_get_hz(clk_sys)/16/hz;
 pwm_set_wrap(0,top-1);pwm_set_chan_level(0,0,top/16);pwm_set_enabled(0,true);
 stop=time_us_32()+95000;
 }}
