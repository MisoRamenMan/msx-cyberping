// 背景 (VRAM ページ 1 の 256 ライン = 65536 バイト) と、パレット・文字・漢字の表を作る。
//  usage: MakeAssets.exe <CPING.DAT> <assets.inc>
//  0-211 ライン: 街 (雨・車・ビル・数字なし)。212-255 ライン: 部品 (ビル・もや・炎・車)
using System; using System.Collections.Generic; using System.IO; using System.Text;
static class A {
 static int[,] v=new int[512,256];
 static readonly int[] PAL={0,1,12,123,311,520,741,764,713,267,234,112,431,777,264,301};
 public static readonly int[] BW={20,22,18,22,20,24,20,18,20,22,18,20,18};
 static void P(int x,int y,int c){if(x>=0&&y>=0&&x<512&&y<256)v[x,y]=c;}
 static void R(int x,int y,int w,int h,int c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)P(x+i,y+j,c);}
 static void Box(int x,int y,int w,int h,int c){R(x,y,w,1,c);R(x,y+h-1,w,1,c);R(x,y,2,h,c);R(x+w-2,y,2,h,c);}
 static int[] bay={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
 static bool D(int x,int y,double p){return (bay[(y&3)*4+((x/2)&3)]+.5)/16<p;}
 // 漢字は東雲フォント 16 ドット (tools/shinonome、Public Domain)。文字の番号は JIS X 0208 = EUC-JP の上位ビットを落としたもの
 static Dictionary<int,int[]> bdf;
 static void LoadBdf(){bdf=new Dictionary<int,int[]>();int e=0;string[] l=File.ReadAllLines("tools/shinonome/shnmk16.bdf",Encoding.GetEncoding(28591));
  for(int i=0;i<l.Length;i++){if(l[i].StartsWith("ENCODING "))e=int.Parse(l[i].Substring(9));if(l[i]=="BITMAP"){var r=new int[16];for(int j=0;j<16&&l[i+1+j]!="ENDCHAR";j++)r[j]=Convert.ToInt32(l[i+1+j],16);bdf[e]=r;}}}
 static bool[,] Glyph(char ch){if(bdf==null)LoadBdf();var b=Encoding.GetEncoding(51932).GetBytes(ch.ToString());int[] q;if(b.Length!=2||!bdf.TryGetValue((b[0]&127)<<8|(b[1]&127),out q))throw new Exception("字がない: "+ch);
  var g=new bool[16,16];for(int y=0;y<16;y++)for(int x=0;x<16;x++)g[x,y]=(q[y]&(0x8000>>x))!=0;return g;}
 static void T(int x,int y,string s,int c,int sx=1){foreach(char ch in s){if(ch>255){var g=Glyph(ch);for(int j=0;j<16;j++)for(int i=0;i<16;i++)if(g[i,j])R(x+i*sx,y+j,sx,1,c);x+=16*sx;}
   else{for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(F57.On(ch,i,j))P(x+i+1,y+j,c);x+=8;}}}
 static void Tower(int x,int w,int top,int bot,int c,int lit,int dens,Random rn){R(x,top,w,bot-top,c);for(int y=top+4;y<bot-1;y+=4)for(int i=x+4;i<x+w-4;i+=6)if(rn.Next(100)<dens)R(i,y,3,1,lit);}
 static void Flame(int x,int y,int n,int sway){for(int j=0;j<n;j++){int w=(int)(2+6*Math.Sin(Math.PI*j/n));R(x+3-w+j*sway/8,y-1-j,w*2,1,j<n/3?7:j<n*2/3?6:5);}}
 static void Car(int x,int y,int dir){R(x,y,18,3,1);R(x+4,y-2,9,2,10);R(dir>0?x+17:x-1,y,3,2,13);R(dir>0?x-1:x+17,y,3,2,8);R(x+6,y+3,6,1,9);
  for(int i=0;i<56;i++){int hw=1+i/12;for(int j=-hw;j<=hw;j++){int px=dir>0?x+20+i:x-2-i,py=y+1+j+i/12;if(py<512-256&&py>=y-4&&D(px,py,.55-i*.009))P(px,py,7);}}}
 static void Main(string[] a){
  var rn=new Random(19);int[] sky={0,1,2,3,4,5},sy={0,14,48,80,100,122};
  for(int y=0;y<150;y++){int k=0;while(k<4&&y>=sy[k+1])k++;double p=Math.Min(1,(y-sy[k])/(double)(sy[k+1]-sy[k]));for(int x=0;x<512;x++)P(x,y,D(x,y,p)?sky[k+1]:sky[k]);}
  foreach(int[] q in new[]{new[]{236,-70},new[]{262,64}})for(int y=0;y<78;y++){double t=(78-y)/78.0;int c=(int)(q[0]+q[1]*t),hw=(int)(2+16*t);for(int x=c-hw;x<=c+hw;x++)if(D(x,y,.34-.22*t))P(x,y,3);}
  for(int y=62;y<139;y++){int hw=Math.Min(118,26+(y-62)*92/66);hw-=hw%8;R(248-hw,y,hw*2,1,11);if(y%4==1)for(int x=250-hw;x<246+hw;x+=4)if(rn.Next(10)<5)R(x,y,2,1,y<84?6:12);P(248-hw,y,5);P(247+hw,y,5);}
  R(222,58,52,4,11);R(222,58,52,1,6);R(246,46,3,12,11);R(246,45,3,2,8);
  int[,] ch={{128,84},{150,92},{352,88}};for(int i=0;i<3;i++)R(ch[i,0],ch[i,1],6,55,0);
  R(150,40,7,1,7);R(158,40,3,1,8);R(300,74,5,1,7);R(306,74,2,1,8);R(176,66,4,1,7);R(181,66,2,1,8);
  // 部品: 炎 (背景ごと切り抜く 20x16、3 か所 x 3 こま)
  for(int i=0;i<3;i++)for(int f=0;f<3;f++){int x0=ch[i,0]-4,y0=ch[i,1]-16;var sv=new int[20,16];for(int y=0;y<16;y++)for(int x=0;x<20;x++)sv[x,y]=v[x0+x,y0+y];
   Flame(ch[i,0],ch[i,1],new[]{13,10,12}[i]+new[]{0,2,-2}[f],new[]{2,4,0}[f]);
   for(int y=0;y<16;y++)for(int x=0;x<20;x++){v[280+(i*3+f)*20+x,225+y]=v[x0+x,y0+y];if(f>0)v[x0+x,y0+y]=sv[x,y];}
   if(f==0&&i<9)for(int y=0;y<16;y++)for(int x=0;x<20;x++)v[x0+x,y0+y]=sv[x,y];}
  // 手前のビル
  Tower(0,92,22,150,0,12,13,rn);Tower(18,46,8,24,0,12,10,rn);R(38,0,3,9,0);R(38,1,3,2,8);R(92,60,8,90,0);
  Tower(372,140,6,150,0,12,9,rn);R(362,84,10,66,0);R(440,0,3,7,0);
  R(352,12,156,42,15);Box(352,12,156,42,8);T(360,16,"下り",8);T(364,40,"DOWN",8);T(468,45,"KB/s",7);
  R(384,60,124,34,2);Box(384,60,124,34,9);T(390,63,"上り",9);T(394,83,"UP",9);T(468,84,"KB/s",9);
  for(int x=344;x<512;x++)for(int y=8;y<58;y++)if((x<352||x>=508||y<12||y>=54)&&D(x,y,.25))P(x,y,8);
  R(6,34,42,73,0);Box(6,34,42,73,8);for(int i=0;i<4;i++)T(11,37+i*17,"接続品質"[i].ToString(),8,2);
  for(int j=31;j<110;j++)for(int i=0;i<56;i++)if((i<6||i>=48||j<34||j>=107)&&D(i,j,.22))P(i,j,8);
  R(56,40,32,64,0);Box(56,40,32,64,14);for(int i=0;i<5;i++)R(61,91-i*11,22,8,2);
  R(438,98,68,36,0);R(440,100,64,20,0);Box(440,100,64,20,6);
  // 路面
  R(0,139,512,17,0);for(int y=143;y<156;y++)for(int x=0;x<512;x++){int s=v[Math.Min(511,Math.Max(0,x+rn.Next(5)-2)),Math.Max(0,138-(y-142)*3)];if(s>4&&s!=11&&s!=10&&D(x,y,.5))P(x,y,s);}
  for(int y=144;y<156;y+=2)for(int x=0;x<512;x++){if(x>10&&x<46&&rn.Next(3)==0)P(x,y,8);if(x>350&&x<506&&rn.Next(4)==0)P(x,y,x<430?8:9);if(x>150&&x<340&&rn.Next(6)==0)P(x,y,5);}
  for(int y=139;y<143;y++)for(int x=100;x<362;x++)if(D(x,y,(y-126)/40.0))P(x,y,5);
  foreach(int x in new[]{112,146,164,214,268,300,322,346}){int y=139+(x%5);for(int j=0;j<4;j++)R(x-4-j*3,y+j,8+j*6,1,0);R(x-1,y+3,2,10,x%4==0?9:x%3==0?6:0);R(x-5,y+7,9,9,0);}
  R(0,156,512,56,0);R(0,156,512,1,5);R(0,158,512,1,4);
  string[] lb={"規格","機器","端末","中継","外部","測定"};for(int i=0;i<6;i++){int x=10+(i/2)*164,y=162+(i%2)*19;T(x,y,lb[i],5);if(i%2==0&&i>0)R(i==4?333:x-10,162,2,35,4);}
  T(48,167,"802.11n 2.4GHz",6);R(0,201,512,11,4);T(28,203,"[SPACE]SCAN [H]HISTORY [D]DIAG [W]WATCH [I]IP [ESC]EXIT",7);
  // 部品: ビル (上から h ラインを写す)、もや (色 0 = 透明)、車
  int bx=0;for(int i=0;i<13;i++){Tower(bx,BW[i],212,256,1,i<7?6:9,34,rn);R(bx,212,BW[i],1,i<7?5:9);R(bx,212,1,44,i<7?5:3);bx+=BW[i];}
  for(int y=0;y<13;y++)for(int x=0;x<262;x++){int c=D(100+x,126+y,y/40.0)?5:0;if(x<248)P(264+x,212+y,c);else P(264+x-248,225+y,c);}
  R(264,242,168,14,0);Car(265,246,1);Car(348+64,246,-1);
  var o=new byte[65536];for(int y=0;y<256;y++)for(int x=0;x<512;x+=2)o[y*256+x/2]=(byte)(v[x,y]<<4|v[x+1,y]);File.WriteAllBytes(a[0],o);
  // assets.inc
  var s2=new StringBuilder("; tools/MakeAssets.cs が作る (手で直さない)\npal_data:\n");foreach(int n in PAL)s2.AppendFormat("        db {0}, {1}\n",(n/100)<<4|n%10,n/10%10);
  s2.Append("bw_tab: db "+string.Join(", ",BW)+"\nfont:\n");
  for(int c=32;c<127;c++){var r=new int[8];for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(F57.On((char)c,x,y))r[y]|=0x40>>x;s2.Append("        db "+string.Join(",",r)+"\n");}
  string[,] ks={{"k_hist","測定履歴"},{"k_diag","接続診断"},{"k_watch","見張り中"},{"k_idle","待機中"},{"k_busy","通信中"},{"k_err","異常有"},{"k_self","本機"},{"k_rtr","中継機"},{"k_ext","外部回線"},{"k_dns","ＤＮＳ"},{"k_srv","測定先"},
   {"k_el","経過"},{"k_cut","途切れ"},{"k_max","最長"},{"k_avg","平均"},{"m_ok","異常なし"},{"m_wifi","無線の接続なし"},{"m_rtr","中継機の応答なし"},{"m_ext","外部回線の応答なし"},{"m_dns","ＤＮＳの応答なし"},{"m_srv","測定先の応答なし"},{"m_run","診断中"},{"m_none","記録なし"}};
  var idx=new List<char>();for(int i=0;i<ks.GetLength(0);i++){s2.Append(ks[i,0]+": db ");foreach(char c in ks[i,1]){if(!idx.Contains(c))idx.Add(c);s2.Append(idx.IndexOf(c)+",");}s2.Append("255\n");}
  s2.Append("kfont:\n");foreach(char c in idx){var g=Glyph(c);var l=new List<string>();for(int y=0;y<16;y++){int w=0;for(int x=0;x<16;x++)if(g[x,y])w|=0x8000>>x;l.Add((w>>8)+","+(w&255));}s2.Append("        db "+string.Join(",",l)+"\n");}
  File.WriteAllText(a[1],s2.ToString(),new UTF8Encoding(false));Console.WriteLine("漢字 "+idx.Count+" 字");
 }}
