// Рисуем собственные спрайты в сетке пикселей. Один пиксель на экране занимает 3 x 3.
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;

class DrawSprites {
 static Bitmap page;
 static Graphics g;
 static string root;
 const int ink=0x171632,deep=0x30274b,navy=0x283359,blue=0x486598,sky=0x5bdfef,
   ice=0xe6ffff,orange=0xff843b,gold=0xffd469,red=0xd33c50,lime=0x95d769,leaf=0x409378;
 static void Sheet(int w,int h){
  page=new Bitmap(w,h);g=Graphics.FromImage(page);
  g.SmoothingMode=SmoothingMode.None;g.PixelOffsetMode=PixelOffsetMode.Half;
 }
 static Color C(int v){return Color.FromArgb(unchecked((int)0xff000000)|v);}
 static void R(int x,int y,int w,int h,int c){using(var b=new SolidBrush(C(c)))g.FillRectangle(b,x,y,w,h);}
 static void L(int x,int y,int u,int v,int c){using(var p=new Pen(C(c)))g.DrawLine(p,x,y,u,v);}
 static void O(int x,int y,int w,int h,int c){using(var b=new SolidBrush(C(c)))g.FillEllipse(b,x,y,w,h);}
 static void Save(string name){
  var path=Path.Combine(root,name+".png");Directory.CreateDirectory(Path.GetDirectoryName(path));
  page.Save(path,ImageFormat.Png);g.Dispose();page.Dispose();
 }
 static void Feet(int n,int x,int y,int cloth){
  int[] cycle={0,3,5,3,0,-3,-5,-3};
  for(int side=-1;side<=1;side+=2){
   int toe=x+side*cycle[n],floor=y-(cycle[(n+2)%8]*side>0?2:0);
   int knee=x+side*cycle[n]/2+1;
   R(knee-3,y-9,6,6,ink);R(knee-2,y-9,4,5,side<0?navy:cloth);
   R(toe-2,floor-5,5,5,ink);R(toe-1,floor-4,3,2,blue);
   R(toe-2,floor-2,7,3,ink);R(toe-1,floor-2,4,1,cloth);
  }
 }
 static void Courier(int n){
  Sheet(24,28);int d=n%4==2?1:0;
  if(n==0){R(7,19,10,9,ink);R(8,21,3,5,blue);R(13,21,3,5,blue);R(12,26,7,2,ink);}
  else Feet(n,11,27,blue);
  R(6,10+d,11,11,ink);R(7,11+d,9,7,orange);R(8,12+d,6,5,gold);
  R(4,11+d,5,8,ink);R(5,12+d,3,5,blue);R(5,12+d,2,1,sky);
  R(11,17+d,3,3,deep);R(12,18+d,2,1,ice);
  for(int i=1;i<=8;i++)R(i,10+d+(i+n)%7/4,2,2,red);
  R(5,10+d,10,3,red);R(7,10+d,8,1,orange);
  R(6,2+d,14,9,ink);R(8,d,10,12,ink);R(7,3+d,12,5,orange);
  R(9,1+d,8,6,gold);R(10,1+d,5,1,ice);R(6,4+d,14,2,orange);
  R(11,5+d,10,6,ink);R(13,6+d,7,3,0x307599);R(13,6+d,6,2,sky);
  R(14,6+d,2,2,ice);R(7,6+d,4,4,deep);R(8,7+d,2,2,sky);
  R(9,13+d,8,5,ink);R(10,14+d,5,3,orange);R(10,14+d,4,1,gold);
  R(15,14+d,3,3,blue);
  Save("Runner/"+(n+1));
 }
 static void Zombie(int n){
  Sheet(24,28);int d=n%4==2?1:0;
  Feet(n,13,27,0x754078);
  R(8,9+d,11,12,ink);R(9,10+d,9,9,0x863e71);R(10,11+d,5,6,0xc45a71);
  R(8,16+d,5,2,deep);R(14,17+d,2,4,0x863e71);
  R(5,3+d,12,9,ink);R(7,1+d,9,12,ink);R(6,4+d,10,6,leaf);
  R(6,4+d,8,5,lime);R(8,3+d,5,1,lime);
  R(5,6+d,8,3,ink);R(6,6+d,2,2,gold);R(10,6+d,2,2,gold);
  R(6,10+d,5,2,deep);R(7,10+d,1,1,ice);R(9,10+d,1,1,ice);
  R(11,9+d,5,3,leaf);R(14,7+d,3,2,lime);
  R(8,1+d,10,2,deep);R(11,d,2,3,deep);R(15,2+d,3,4,deep);
  R(3,12+d,11,5,ink);R(3,13+d,7,3,leaf);R(2,12+d,4,2,lime);
  R(1,14+d,3,2,lime);R(9,13+d,5,3,0x73335f);R(10,13+d,3,1,0xe37578);
  Save("Walker/"+(n+1));
 }
 static void Props(){
  Sheet(14,7);R(0,0,9,4,ink);R(1,1,7,1,ice);R(1,3,3,4,ink);R(1,4,2,2,red);
  R(7,2,2,1,blue);Save("Pistol");
  Sheet(14,7);R(0,1,12,4,ink);R(11,2,3,2,ink);R(4,0,3,2,navy);
  R(1,2,8,1,blue);R(7,2,4,1,gold);R(5,4,3,3,ink);R(1,4,2,2,deep);
  Save("Auto");
  Sheet(16,14);R(4,0,8,3,ink);R(5,1,6,1,sky);R(0,2,16,12,ink);
  R(1,3,14,9,leaf);R(1,3,14,2,0x91ffc5);R(1,6,14,1,navy);R(4,5,8,7,deep);
  for(int i=5;i<=9;i+=2){R(i,7,1,4,gold);R(i,6,1,1,ice);}Save("Ammo");
  Sheet(48,85);R(3,8,42,77,ink);R(5,9,38,76,blue);R(8,16,32,69,deep);
  R(9,17,30,68,ink);R(11,18,26,67,0x176577);R(13,20,22,65,leaf);
  R(15,22,18,63,0x96edcc);R(0,1,48,15,ink);R(1,2,46,13,navy);
  R(7,7,26,3,sky);for(int i=0;i<6;i++)R(29+i,3+i,5,12-2*i,sky);
  for(int i=20;i<85;i+=9){R(4,i,3,4,gold);R(41,i,3,4,gold);}
  Save("Exit");
 }
 static void City(){
  Sheet(512,180);var rng=new Random(13);
  int[] bands={0x302459,0x563476,0x80468a,0xb9598b,0xe47280,0xff9779,0xffb978,0xffdc92};
  for(int n=0;n<8;n++)R(0,n*14,512,15,bands[n]);
  for(int i=0;i<60;i++){
   int x=rng.Next(512),y=rng.Next(6,84);
   R(x,y,rng.Next(9,44),1,bands[y/14+1]);
  }
  O(202,27,65,65,0xffeaaa);O(207,32,55,55,0xfff1bb);
  for(int n=0;n<5;n++)R(202,65+n*5,65,1+n/2,bands[(65+n*5)/14]);
  for(int pass=0;pass<3;pass++){
   int c=new[]{0xaf5578,0x70416c,0x442f5f}[pass];
   for(int x=0;x<512;){
    int w=rng.Next(9,28),top=rng.Next(56+pass*14,104+pass*9);
    R(x,top,w,160-top,c);R(x+2,top-4,w/2,4,c);R(x+4,top-11,1,11,c);
    R(x+4,top-11,1,1,gold);
    for(int y=top+3;y<132;y+=5)for(int j=x+2;j<x+w-2;j+=4)
     if(rng.Next(6)==0)R(j,y,2,2,pass==0?0xffaa78:0xea7880);
    x+=w+1;
   }
  }
  for(int x=32;x<512;x+=137){
   R(x,46,5,92,0x4c315d);R(x-1,45,7,3,deep);R(x+2,38,1,8,deep);R(x+2,38,1,1,gold);
   R(x-10,51,24,2,deep);R(x-7,59,18,2,deep);
   for(int i=0;i<137;i++){
    int sag=i*(137-i)/360;R(x+i-7,53+sag,1,1,deep);R(x+i-5,57+sag,1,1,deep);
   }
  }
  for(int i=0;i<7;i++){
   int x=rng.Next(115,190),y=rng.Next(30,53);
   L(x-3,y-1,x,y+1,deep);L(x,y+1,x+3,y-1,deep);
  }
  Save("Sunset");
  Sheet(1280,180);
  for(int x=0;x<1280;x+=16){R(x,120,2,32,navy);R(x,120,1,28,blue);}
  R(0,120,1280,2,navy);R(0,127,1280,1,navy);R(0,119,1280,1,0xc96a83);
  for(int x=0;x<1280;x+=128){
   R(x+15,86,3,65,deep);R(x+16,87,1,62,blue);R(x+14,84,20,4,ink);R(x+22,87,11,2,gold);
   R(x+24,89,7,1,ice);R(x+13,128,7,19,ink);R(x+14,128,2,16,blue);
   for(int k=0;k<2;k++){
    int u=x+77+k*22;
    R(u,127,21,19,ink);R(u+1,128,19,17,0x564371);
    L(u+3,130,u+17,143,deep);L(u+3,143,u+17,130,deep);
    R(u+1,128,19,1,0xc87678);R(u+2,132,2,7,blue);
   }
  }
  R(0,146,1280,34,ink);R(0,146,1280,2,0xff9a73);R(0,148,1280,5,0x7f526f);
  for(int x=0;x<1280;x+=32){
   R(x,146,1,7,navy);R(x,154,31,5,deep);R(x+1,155,28,1,blue);
   for(int i=0;i<3;i++)L(x+7+i*6,151,x+10+i*6,148,deep);
   R(x+23,155,5,1,sky);
  }
  Save("Bridge");
 }
 static void Main(string[] args){
  root=args[0];
  for(int i=0;i<8;i++){Courier(i);Zombie(i);}
  Props();City();
 }
}
