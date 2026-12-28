// Orbit Maze: four annuli, eight sectors each. One entrance to the goal.
#define STEP 0.7853981634f
typedef struct {float x,y,dx,dy,inv;} Wall;
static Wall walls[240];
static int count;
static unsigned seed;
static unsigned roll(void){
 seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
}
static float closest(Wall w,float *x,float *y){
 *x-=w.x;*y-=w.y;
 float t=(*x*w.dx+*y*w.dy)*w.inv;
 t=t<0?0:t>1?1:t;
 *x-=t*w.dx;*y-=t*w.dy;
 return *x**x+*y**y;
}
static void add(float r,float a,float R,float b){
 float x=r*cosf(a),y=r*sinf(a),dx=R*cosf(b)-x,dy=R*sinf(b)-y;
 walls[count++]=(Wall){x,y,dx,dy,1/(dx*dx+dy*dy)};
}
static int depth[32],startCell;
static bool inner[32],side[32];
static void visit(int c,int level){
 depth[c]=level;
 if(c>=24&&level>depth[startCell])startCell=c;
 int n[4]={c-8,c+8,(c&~7)|((c+1)&7),(c&~7)|((c+7)&7)};
 for(int i=4;i;i--){
 int j=roll()%i,k=n[j];n[j]=n[i-1];
 if(k<0||k>=32||depth[k])continue;
 if(k==c+8)inner[k]=false;
 else if(k==c-8)inner[c]=false;
 else side[((c+1)&7)==(k&7)?k:c]=false;
 visit(k,level+1);
 }}
static void generate(void){
 count=0;startCell=24;
 for(int i=0;i<32;i++){depth[i]=0;inner[i]=side[i]=true;}
 int entry=roll()%8;inner[entry]=false;visit(entry,1);
 for(int i=0;i<32;i++){
 float r=45+46*(i/8),a=STEP*(i%8);
 if(side[i])add(r,a,r+46,a);
 if(inner[i])for(int j=0;j<6;j++)add(r,a+STEP*j/6,r,a+STEP*(j+1)/6);
 }}
static bool touched;
static float advance(float *x,float *y,float *vx,float *vy,float dt){
 touched=false;float hit=0;
 int steps=1+(int)((fabsf(*vx)+fabsf(*vy))*dt/4);
 for(int j=0;j<steps;j++){
 *x+=*vx*dt/steps;*y+=*vy*dt/steps;
 for(int pass=0;pass<3;pass++){
 bool moved=false;
 for(int i=-1;i<count;i++){
 float u=*x,v=*y,d,delta;
 if(i<0){
 d=sqrtf(u*u+v*v);if(d<=218)continue;
 u=-u;v=-v;delta=d-218;
 }else{
 d=closest(walls[i],&u,&v);if(d>=196||d<1e-8f)continue;
 d=sqrtf(d);delta=14-d;
 }
 touched=true;moved=true;u/=d;v/=d;*x+=delta*u;*y+=delta*v;
 float s=-(*vx*u+*vy*v);
 if(s>hit)hit=s;
 if(s>0){float k=s*(s>45?1.68f:1.f);*vx+=k*u;*vy+=k*v;}
 }
 if(!moved)break;
 }}
 return hit;
}

// Rearm after two pixels of clear space, including at arc segment joins.
static bool newContact(bool *armed,float x,float y){
 if(touched){bool first=*armed;*armed=false;return first;}
 if(*armed||x*x+y*y>=216*216)return false;
 for(int i=0;i<count;i++){
 float u=x,v=y;if(closest(walls[i],&u,&v)<256)return false;
 }
 *armed=true;return false;
}
