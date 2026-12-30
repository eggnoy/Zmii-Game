#define ZMII_GAME_TEST
#include "game.cpp"
#include <iostream>
using namespace std;
void test(bool condition,const char* name){if(!condition)throw runtime_error(name);cout<<"OK "<<name<<endl;}
int main(int argc,char**argv){
 try{
  game.width=320;game.height=200;game.fps=240;game.open();
  const auto h=game.window;
  test(h&&IsWindow(h)&&!IsWindowVisible(h),"private offscreen window");
  PostMessageW(h,WM_KEYDOWN,VK_SPACE,0);game.begin();
  test(game.input.state(32)==3,"Space held and just pressed");
  PostMessageW(h,WM_KEYDOWN,VK_SPACE,1u<<30);game.begin();
  test(game.input.state(32)==1,"repeat ignored, held remains true");
  PostMessageW(h,WM_KEYUP,VK_SPACE,0);game.begin();
  test(game.input.state(32)==4,"key release");
  PostMessageW(h,WM_KEYDOWN,VK_SPACE,0);PostMessageW(h,WM_KEYUP,VK_SPACE,0);game.begin();
  test(game.input.state(32)==6,"very short press captured");
  PostMessageW(h,WM_MOUSEMOVE,0,MAKELPARAM(30,40));game.begin();
  test(game.input.x==30&&game.input.y==40,"mouse coordinates");
  auto folder=fs::path("frames");fs::create_directories(folder);
  CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
  for(int n=1;n<=51;n++){
   auto img=comet(n-1,51);
   auto file=folder/(to_string(n)+".png");
   check(img->Save(file.c_str(),&png,nullptr)==Gdiplus::Ok,L"PNG");
  }
  double a[]={51,24,0,0,0};
  int id=int(game.command("Animation",0,a,L"frames"));auto& s=game.get(id);
  test(s.images.size()==51,"real folder with 51 PNG frames");
  auto pixel=[](Image b,int x,int y){Color c;b->GetPixel(x,y,&c);return c.GetValue();};
  for(int j=0;j<51;j++){
   auto reference=comet(j,51);
   for(int x=0;x<13;x++)if(pixel(s.images[j],x,15)!=pixel(reference,x,15))throw runtime_error("order");
  }
  test(true,"natural sort 1..51");
  s.advance(.5);test(s.frame==12,"animation rate");s.advance(2);test(s.frame==9,"wrap");
  s.playing=false;s.advance(2);test(s.frame==9,"pause");s.playing=true;s.loop=false;s.advance(3);test(s.frame==50&&!s.playing,"non-looping playback");
  s.x=50;s.y=20;game.draw();
  vector<unsigned> first;
  for(int x=0;x<48;++x)for(int y=0;y<32;y++)first.push_back(pixel(game.screen,50+x,20+y));
  test(first[30*32+15]!=first[0],"rendered to scene");
  for(int i=0;i<4;i++){
   game.command(i&1?"left":"right",id,a,L"");
   game.command(i&2?"up":"down",id,a,L"");
   game.draw();
   for(int x=0;x<48;x++)for(int y=0;y<32;y++)
    if(first[(i&1?47-x:x)*32+(i&2?31-y:y)]!=pixel(game.screen,50+x,20+y))throw runtime_error("flip");
  }
  test(true,"four lossless orientations");
  Actor b;b.w=10;b.h=10;b.x=98;b.y=20;test(!s.overlaps(b),"touching edge");b.x=97;test(s.overlaps(b),"one pixel overlap");
  game.command("reset",0,a,L"");test(!IsWindow(h),"cleanup");return 0;
 }catch(exception&x){cerr<<x.what()<<endl;}catch(const wstring&s){wcerr<<s<<endl;}return 1;
}
