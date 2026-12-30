#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
#include <string>
#include <filesystem>
#include <chrono>
#include <memory>
#include <array>
using namespace std;
namespace fs=std::filesystem;
using Time=chrono::steady_clock;
using Image=shared_ptr<Gdiplus::Bitmap>;
using Gdiplus::Color;
using Gdiplus::Graphics;
using Gdiplus::SolidBrush;
static void check(bool valid,const wchar_t* reason){if(!valid)throw wstring(reason);}
static int whole(double n,int lo,int hi){
 check(isfinite(n)&&n>=lo&&n<=hi&&n==trunc(n),L"Неверный размер, номер или частота");
 return (int)n;
}
static float coord(double x){check(isfinite(x)&&abs(x)<1.e7,L"Координата вне диапазона");return (float)x;}
static Color color(double rgb){return Color(0xff000000u|whole(rgb,0,0xffffff));}
struct Actor{
 double x=0,y=0,w=0,h=0,frame=0,rate=12,alpha=255,layer=0;
 bool fx=false,fy=false,visible=true,playing=true,loop=true;
 vector<Image> images;
 void advance(double dt){
  if(playing&&images.size()>1){
   frame+=dt*rate;
   if(frame>=images.size()){
    if(loop)frame=fmod(frame,double(images.size()));
    else{frame=images.size()-1;playing=false;}
   }
  }
 }
 bool overlaps(const Actor& b)const{return x<b.x+b.w&&b.x<x+w&&y<b.y+b.h&&b.y<y+h;}
 void paint(Graphics& g)const{
  if(!visible||alpha<=0)return;
  auto& bitmap=images.at(size_t(frame));
  auto st=g.Save();
  g.TranslateTransform(float(round(x)+(fx?w:0)),float(round(y)+(fy?h:0)));
  g.ScaleTransform(fx?-1.f:1.f,fy?-1.f:1.f);
  Gdiplus::ImageAttributes attr;
  Gdiplus::ColorMatrix m={};for(int i=0;i<5;i++)m.m[i][i]=1;
  m.m[3][3]=float(alpha/255);attr.SetColorMatrix(&m);attr.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
  g.DrawImage(bitmap.get(),Gdiplus::RectF(0,0,float(w),float(h)),0,0,float(bitmap->GetWidth()),float(bitmap->GetHeight()),Gdiplus::UnitPixel,&attr);
  g.Restore(st);
 }
};
struct Input {
 array<bool,256> down{},press{},release{};
 int x=0,y=0,wheel=0;
 void key(unsigned k,bool held){
  if(k>=256||down[k]==held)return;
  down[k]=held;(held?press:release)[k]=true;
 }
 int state(int k)const{return down.at(k)+2*press.at(k)+4*release.at(k);}
 void begin(){press.fill(false);release.fill(false);wheel=0;}
 void clear(){down.fill(false);begin();}
};
struct Draw{
 string op;float x,y,a,b;Color tint;wstring text;
 void paint(Graphics&g)const{
  SolidBrush brush(tint);
  if(op=="box")g.FillRectangle(&brush,x,y,a,b);
  else if(op=="circle")g.FillEllipse(&brush,x-a,y-a,2*a,2*a);
  else if(op=="line"){Gdiplus::Pen p(tint,2.f);g.DrawLine(&p,x,y,a,b);}
  else{
   Gdiplus::Font f(L"Segoe UI",a,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
   g.DrawString(text.c_str(),-1,&f,Gdiplus::PointF(x,y),&brush);
  }
 }
};
// Original pixel-art ship. Each frame has independent pixels and a transparent background.
static Image comet(int i,int count){
 Image b=make_shared<Gdiplus::Bitmap>(48,32,PixelFormat32bppPARGB);
 Graphics g(b.get());g.Clear(Color(0,0,0,0));
 auto fill=[&](int x,int y,int w,int h,unsigned rgb){
  SolidBrush brush(Color(0xff000000|rgb));g.FillRectangle(&brush,x,y,w,h);
 };
 double phase=i*6.28318530718/max(count,1);
 int end=int(5+4*sin(phase*3));
 fill(end,13,16-end,6,0xff7965);fill(end+3,15,14-end,2,0xffe399);
 fill(12,6,5,20,0x34659a);fill(16,3,7,26,0x5d91da);fill(21,6,6,20,0x83aaff);
 fill(13,10,23,12,0xc3e6ee);fill(22,8,13,16,0xf5f9fa);fill(35,11,6,10,0x83ffe3);
 fill(41,14,4,4,0xf5ffff);fill(26,11,8,8,0x152947);fill(28,12,5,4,0x32bfc3);
 fill(28,12,2,2,0xffffff);fill(17,5,4,2,0x95ffe1);fill(17,25,4,2,0x224b80);
 return b;
}
static unsigned long long pixels(const vector<Image>& frames){
 unsigned long long n=0;for(auto& b:frames)n+=(unsigned long long)b->GetWidth()*b->GetHeight();return n;
}
static vector<Image> readFrames(wstring path,int count,bool animated,unsigned long long budget){
 vector<Image> frames;
 if(path.empty()){
  if(!count)count=animated?12:1;
  check((unsigned long long)count*48*32<=budget,L"Слишком много кадров в памяти");
  for(int i=0;i<count;i++)frames.push_back(comet(i,count));
  return frames;
 }
 vector<fs::path> paths;
 if(!animated)paths.emplace_back(path);
 else{
  check(fs::is_directory(path),L"Папка анимации не найдена");
  for(auto&entry:fs::directory_iterator(path)){
   auto ext=entry.path().extension().wstring();
   if(entry.is_regular_file()&&(!_wcsicmp(ext.c_str(),L".png")||!_wcsicmp(ext.c_str(),L".jpg")||!_wcsicmp(ext.c_str(),L".jpeg")||!_wcsicmp(ext.c_str(),L".bmp")))paths.push_back(entry.path());
  }
  sort(paths.begin(),paths.end(),[](auto&a,auto&b){return StrCmpLogicalW(a.c_str(),b.c_str())<0;});
  check(!paths.empty(),L"В папке нет кадров PNG, JPG или BMP");
  check(!count||size_t(count)<=paths.size(),L"Кадров в папке меньше, чем запрошено");
  if(count)paths.resize(count);
  check(paths.size()<=2048,L"В одной анимации допускается до 2048 кадров");
 }
 for(auto&file:paths){
  Gdiplus::Bitmap original(file.c_str());
  if(original.GetLastStatus()!=Gdiplus::Ok)throw wstring(L"Не загружена картинка ")+file.wstring();
  int w=original.GetWidth(),h=original.GetHeight();auto amount=(unsigned long long)w*h;
  check(w>0&&h>0&&w<=8192&&h<=8192&&amount<=budget,L"Превышен размер кадра или общий объём картинок");
  budget-=amount;
  Image frame=make_shared<Gdiplus::Bitmap>(w,h,PixelFormat32bppPARGB);
  Graphics copy(frame.get());copy.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
  check(copy.DrawImage(&original,0,0,w,h)==Gdiplus::Ok,L"Ошибка чтения кадра");frames.push_back(frame);
 }
 return frames;
}
struct World;
static LRESULT CALLBACK gameProc(HWND,UINT,WPARAM,LPARAM);
struct World{
 HWND window=nullptr;
 int width=800,height=500,fps=60,next=1;
 long long tick=0;
 double delta=0,elapsed=0;
 Color background=Color(255,17,25,45);
 bool closing=false,started=false;
 Time::time_point last;
 map<int,Actor> actors;
 vector<Draw> drawing;
 Image screen;
 Input input;
 void init(){
  static bool ok=false;
  if(ok)return;
  SetProcessDPIAware();
  Gdiplus::GdiplusStartupInput config;static ULONG_PTR token;
  check(Gdiplus::GdiplusStartup(&token,&config,nullptr)==Gdiplus::Ok,L"Не запустилась графика");
  WNDCLASSW wc{};wc.lpfnWndProc=gameProc;wc.hInstance=GetModuleHandleW(nullptr);wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
  wc.lpszClassName=L"ZmiiGameWindow01";check(RegisterClassW(&wc),L"Ошибка регистрации окна игры");ok=true;
 }
 void open(){
  if(window)return;
  init();DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
  RECT r{0,0,width,height};AdjustWindowRect(&r,style,FALSE);
  window=CreateWindowW(L"ZmiiGameWindow01",L"Змъи · Игры",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,GetModuleHandleW(nullptr),this);
  check(window!=nullptr,L"Не удалось создать игровое окно");
  screen=make_shared<Gdiplus::Bitmap>(width,height,PixelFormat32bppPARGB);
  check(screen->GetLastStatus()==Gdiplus::Ok,L"Не удалось создать буфер сцены");
 }
 void draw(){
  Graphics g(screen.get());g.Clear(background);
  g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
  vector<const Actor*> order;
  for(auto& [id,a]:actors)order.push_back(&a);
  stable_sort(order.begin(),order.end(),[](auto a,auto b){return a->layer<b->layer;});
  for(auto a:order)a->paint(g);
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  for(auto&d:drawing)d.paint(g);
 }
 bool begin(){
  if(closing)return false;
  open();
  if(!started){
   draw();
#ifndef ZMII_GAME_TEST
   ShowWindow(window,SW_SHOW);
#endif
   last=Time::now();started=true;
  }
  input.begin();
  const auto due=last+chrono::microseconds(1000000/fps);
  while(true){
   MSG msg;
   while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
    if(msg.message==WM_QUIT)closing=true;
    TranslateMessage(&msg);DispatchMessageW(&msg);
   }
   if(closing||!window)return false;
   auto now=Time::now();
   if(tick==0||now>=due)break;
   DWORD ms=DWORD(chrono::duration_cast<chrono::milliseconds>(due-now).count());
   MsgWaitForMultipleObjects(0,nullptr,FALSE,max<DWORD>(ms,1),QS_ALLINPUT);
  }
  auto now=Time::now();delta=tick?min(0.25,chrono::duration<double>(now-last).count()):1./fps;
  last=now;elapsed+=delta;
  if(tick){drawing.clear();for(auto& [id,a]:actors)a.advance(delta);}
  ++tick;return true;
 }
 Actor& get(int id){check(actors.count(id),L"Спрайт уже удалён");return actors.at(id);}
 double command(string op,int id,const double* args,const wchar_t* text){
  double a=args[0],b=args[1],c=args[2],d=args[3],e=args[4];
  if(op=="reset"){if(window)DestroyWindow(window);*this=World{};return 0;}
  if(op=="scene"){check(!window,L"Сцена уже открыта. Укажи её размер до создания спрайтов");width=whole(a,120,4096);height=whole(b,80,4096);fps=whole(c,1,240);open();return 0;}
  if(op=="begin")return begin();
  if(op=="draw"){if(!closing&&window){draw();InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);}return 0;}
  if(op=="quit"){closing=true;return 0;}
  if(op=="title"){open();SetWindowTextW(window,text);return 0;}
  if(op=="background"){background=color(a);return 0;}
  if(op=="fps"){fps=whole(a,1,240);return 0;}
  if(op=="delta")return delta;
  if(op=="elapsed")return elapsed;
  if(op=="tick")return double(tick);
  if(op=="screenWidth")return width;
  if(op=="screenHeight")return height;
  if(op=="key")return input.state(whole(a,0,255));
  if(op=="mouseX")return input.x;
  if(op=="mouseY")return input.y;
  if(op=="wheel")return input.wheel;
  if(op=="box"||op=="line"||op=="circle"||op=="label"){
   check(drawing.size()<20000,L"Слишком много фигур в кадре");
   if(op=="label")whole(c,4,512);
   drawing.push_back({op,coord(a),coord(b),coord(c),coord(d),color(e),text});return 0;
  }
  if(op=="Sprite"||op=="Animation"){
   open();unsigned long long budget=96000000;
   for(auto& [k,v]:actors)if(k!=id)budget-=pixels(v.images);
   auto frames=readFrames(text,whole(a,0,2048),op=="Animation",budget);
   check(b>0&&b<=1000,L"Скорость анимации от 0 до 1000 кадров в секунду, не включая 0");
   bool fresh=!id;
   if(fresh){id=next++;actors.emplace(id,Actor{});}
   auto& actor=get(id);
   if(fresh||(actor.w==actor.images[0]->GetWidth()&&actor.h==actor.images[0]->GetHeight())){
    actor.w=frames[0]->GetWidth();actor.h=frames[0]->GetHeight();
   }
   actor.images=move(frames);actor.frame=0;actor.playing=true;actor.rate=b;return id;
  }
  auto& s=get(id);
  if(op=="remove"){actors.erase(id);return 0;}
  if(op=="left"){s.fx=true;return 0;}if(op=="right"){s.fx=false;return 0;}
  if(op=="up"){s.fy=true;return 0;}if(op=="down"){s.fy=false;return 0;}
  if(op=="pause"){s.playing=false;return 0;}if(op=="play"){s.playing=true;return 0;}
  if(op=="hit")return s.overlaps(get(whole(a,1,INT_MAX)));
  if(op=="point")return a>=s.x&&b>=s.y&&a<s.x+s.w&&b<s.y+s.h;
  if(op=="move"){s.x=coord(s.x+a);s.y=coord(s.y+b);return 0;}
  if(op=="length")return s.images.size();
  if(op=="getX")return s.x;if(op=="getY")return s.y;
  if(op=="getW")return s.w;if(op=="getH")return s.h;
  if(op=="getAlpha")return s.alpha;if(op=="getLayer")return s.layer;
  if(op=="getVisible")return s.visible;if(op=="getLoop")return s.loop;
  if(op=="getFrame")return floor(s.frame)+1;if(op=="getSpeed")return s.rate;
  if(op=="setX")s.x=coord(a);
  else if(op=="setY")s.y=coord(a);
  else if(op=="setW")s.w=whole(a,1,16384);
  else if(op=="setH")s.h=whole(a,1,16384);
  else if(op=="setAlpha")s.alpha=whole(a,0,255);
  else if(op=="setLayer")s.layer=coord(a);
  else if(op=="setVisible")s.visible=a!=0;
  else if(op=="setLoop")s.loop=a!=0;
  else if(op=="setFrame")s.frame=whole(a,1,s.images.size())-1;
  else if(op=="setSpeed"){check(a>0&&a<=1000,L"Проверь скорость анимации");s.rate=a;}
  else throw wstring(L"Нет такой игровой команды");
  return 0;
 }
};
static World game;
static LRESULT CALLBACK gameProc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 if(m==WM_NCCREATE)SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
 auto w=reinterpret_cast<World*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(!w)return DefWindowProcW(h,m,wp,lp);
 auto& in=w->input;
 switch(m){
  case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={1,1};return 0;
  case WM_KEYDOWN:if(!(lp&(1u<<30)))in.key(wp,true);return 0;
  case WM_KEYUP:in.key(wp,false);return 0;
  case WM_KILLFOCUS:in.clear();return 0;
  case WM_MOUSEWHEEL:in.wheel+=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;return 0;
  case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_MOUSEMOVE:
   in.x=GET_X_LPARAM(lp);in.y=GET_Y_LPARAM(lp);
   if(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN)SetCapture(h);
   if(m!=WM_MOUSEMOVE){
    in.key((m==WM_LBUTTONDOWN||m==WM_LBUTTONUP)?1:2,m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN);
    if(!in.down[1]&&!in.down[2])ReleaseCapture();
   }return 0;
  case WM_DESTROY:w->window=nullptr;w->closing=true;return 0;
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{
   PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);
   if(w->screen){Graphics g(dc);g.DrawImage(w->screen.get(),0,0,w->width,w->height);}
   EndPaint(h,&ps);return 0;
  }
 }
 return DefWindowProcW(h,m,wp,lp);
}
// Only primitive values cross the C ABI. Never let a C++ exception escape into the host.
extern "C" __declspec(dllexport) const wchar_t* zmiiGame1(const char* op,int id,const double* args,const wchar_t* text,double*out){
 static wstring error;
 try{*out=game.command(op,id,args,text);return nullptr;}
 catch(const wstring& msg){error=msg;return error.c_str();}
 catch(...){return L"Не удалось выполнить игровую команду. Проверь файлы и размеры.";}
}
