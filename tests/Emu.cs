// CPING.BIN を Z80 エミュレータで動かして確かめる。usage: Emu.exe <場面>   (カレント = プロジェクトのフォルダ)
//  場面: ok / loss / nowifi / noapi / nodns / noext / noserver / hang / nofile / watch / real (real は PC の回線で本当に通信する)
//  VDP はコマンドのおよその時間もまねる (動きが重すぎないかを見るため。正確ではない)
using System; using System.Collections.Generic; using System.Diagnostics; using System.Drawing; using System.Drawing.Imaging; using System.IO; using System.Linq; using System.Net; using System.Net.NetworkInformation; using System.Net.Sockets; using System.Text; using System.Text.RegularExpressions;

abstract class Net {
 public byte[] My={192,168,1,16},Mask={255,255,255,0},Gw={192,168,1,1},Dns={192,168,1,1}; public bool Up=true;
 public abstract void Ping(byte[] ip,int id,int seq); public abstract int[] Echo();            // {id, seq} か null
 public abstract bool DnsQ(string n); public abstract int DnsS(out byte[] ip);                 // 1 途中 2 できた -1 だめ
 public abstract void UdpSend(byte[] ip,int port,byte[] d); public abstract byte[] UdpRcv();
 public abstract void Open(byte[] ip,int port); public abstract int State(); public abstract int Avail(); public abstract byte[] Rcv(int max); public abstract bool Send(byte[] d); public abstract void Abort(); public virtual int Free(){return 2048;}
}
class Fake : Net {
 public string Sc; public double DownKB=30,UpKB=18; Random rnd=new Random(3); static double T{get{return Emu.Sec;}}
 List<Tuple<double,int,int>> echo=new List<Tuple<double,int,int>>(); double dnsT=-1; double udpT=-1; public int Pings,TcpOpens; public string LastHost="";
 public static double OutFrom=1e9,OutTo=1e9;
 public override void Ping(byte[] ip,int id,int seq){Pings++;bool gw=ip[0]==192;if(Sc=="hang"||(Sc=="noext"&&!gw))return;if(T>=OutFrom&&T<OutTo)return;if(Sc=="loss"&&Pings%4==0)return;echo.Add(Tuple.Create(T+(Sc=="loss"?.13:.05)+(rnd.NextDouble()-.5)*.01,id,seq));}
 public override int[] Echo(){for(int i=0;i<echo.Count;i++)if(echo[i].Item1<=T){var e=echo[i];echo.RemoveAt(i);return new[]{e.Item2,e.Item3};}return null;}
 public override bool DnsQ(string n){LastHost=n;dnsT=T+.06;return true;}
 public override int DnsS(out byte[] ip){ip=new byte[]{104,16,0,9};if(Sc=="hang")return 1;if(T<dnsT)return 1;return Sc=="nodns"?-1:2;}
 public override void UdpSend(byte[] ip,int port,byte[] d){string s=Encoding.ASCII.GetString(d);if(ip.SequenceEqual(Gw)&&port==1900&&s.StartsWith("M-SEARCH * HTTP/1.1\r\n")&&s.EndsWith("\r\n\r\n"))udpT=T+.1;}
 public override byte[] UdpRcv(){if(udpT<0||T<udpT||Sc=="loss")return null;udpT=-1;return Encoding.ASCII.GetBytes("HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=100\r\nLocation: http://10.9.9.9:52869/gatedesc.xml\r\nST: x\r\n\r\n");}
 bool open;double t0;int port;byte[] dst;StringBuilder req=new StringBuilder();byte[] head;double respT;long body,sent;double rate;bool post;long clen,got;double drained;double lastDrain;
 public override void Open(byte[] ip,int p){open=true;TcpOpens++;t0=T;port=p;dst=ip;req.Clear();head=null;respT=1e9;body=0;sent=0;rate=1e9;post=false;got=0;drained=0;lastDrain=T;}
 bool Dead{get{return Sc=="noserver"&&port==80;}}
 public override int State(){if(!open)return -1;if(Dead||T<t0+.04)return 2;return head!=null&&sent>=head.Length+body?7:4;}
 long Ready(){if(head==null||T<respT)return 0;return Math.Min(head.Length+body,head.Length+(long)((T-respT)*rate));}
 void Drain(){if(!post)return;drained=Math.Min(got,drained+(T-lastDrain)*UpKB*1024);lastDrain=T;if(head==null&&drained>=clen){Respond("",0,1e9);}}
 public override int Avail(){Drain();return (int)Math.Min(60000,Ready()-sent);}
 public override byte[] Rcv(int max){Drain();int n=(int)Math.Min(Math.Min(max,1460*2),Ready()-sent);if(n<=0)return null;var o=new byte[n];for(int i=0;i<n;i++)o[i]=sent+i<head.Length?head[sent+i]:(byte)'0';sent+=n;return o;}
 void Respond(string b,long extra,double r){head=Encoding.ASCII.GetBytes("HTTP/1.1 200 OK\r\nDate: x\r\nConnection: close\r\n\r\n"+b);body=extra;rate=r;respT=T+.02;}
 public override int Free(){Drain();return (int)(2048-(got-drained));}
 public override bool Send(byte[] d){Drain();if(post){if(got-drained+d.Length>2048)return false;foreach(var c in d)if(c!='C')throw new Exception("上りの中身が違う");got+=d.Length;return true;}
  req.Append(Encoding.ASCII.GetString(d));string s=req.ToString();if(!s.EndsWith("\r\n\r\n"))return true;
  if(port==52869){if(!dst.SequenceEqual(Gw))throw new Exception("ルーター以外につないだ");if(!s.StartsWith("GET /gatedesc.xml HTTP/1.1\r\nHost: 192.168.1.1:52869\r\n"))throw new Exception("UPnP の依頼が違う: "+s);Respond("<root><device><friendlyName>UPNP IGD</friendlyName><manufacturer>ACME</manufacturer>\r\n<modelName>AX3000</modelName></device></root>",0,1e9);}
  else{if(!s.Contains("\r\nHost: speed.cloudflare.com\r\n"))throw new Exception("Host がない");
   if(s.StartsWith("GET /cdn-cgi/trace "))Respond("fl=1\nh=speed.cloudflare.com\nip=203.0.113.25\nts=1\ncolo=NRT\nhttp=http/1.1\nloc=JP\n",0,1e9);
   else if(s.StartsWith("GET /__down?bytes="))Respond("",long.Parse(Regex.Match(s,"bytes=(\\d+)").Groups[1].Value),DownKB*1024);
   else if(s.StartsWith("POST /__up ")){clen=long.Parse(Regex.Match(s,"Content-Length: (\\d+)").Groups[1].Value);post=true;lastDrain=T;}
   else throw new Exception("知らない依頼: "+s);}
  return true;}
 public override void Abort(){open=false;}
}
class Real : Net {
 Queue<int[]> echo=new Queue<int[]>();IPAddress res;int dns=1;Socket udp,tcp;IAsyncResult cr;
 public Real(){using(var s=new Socket(AddressFamily.InterNetwork,SocketType.Dgram,ProtocolType.Udp)){s.Connect("1.1.1.1",53);My=((IPEndPoint)s.LocalEndPoint).Address.GetAddressBytes();}
  foreach(var n in NetworkInterface.GetAllNetworkInterfaces()){var p=n.GetIPProperties();foreach(var u in p.UnicastAddresses)if(u.Address.Equals(new IPAddress(My))){Mask=u.IPv4Mask.GetAddressBytes();var g=p.GatewayAddresses.FirstOrDefault(x=>x.Address.AddressFamily==AddressFamily.InterNetwork);if(g!=null)Gw=g.Address.GetAddressBytes();var d=p.DnsAddresses.FirstOrDefault(x=>x.AddressFamily==AddressFamily.InterNetwork);if(d!=null)Dns=d.GetAddressBytes();}}
  udp=new Socket(AddressFamily.InterNetwork,SocketType.Dgram,ProtocolType.Udp);udp.Bind(new IPEndPoint(new IPAddress(My),0));}
 public override void Ping(byte[] ip,int id,int seq){var p=new Ping();p.PingCompleted+=(s,e)=>{if(e.Error==null&&e.Reply.Status==IPStatus.Success)lock(echo)echo.Enqueue(new[]{id,seq});};p.SendAsync(new IPAddress(ip),1000,null);}
 public override int[] Echo(){lock(echo)return echo.Count>0?echo.Dequeue():null;}
 public override bool DnsQ(string n){dns=1;System.Threading.ThreadPool.QueueUserWorkItem(_=>{try{res=System.Net.Dns.GetHostAddresses(n).First(a=>a.AddressFamily==AddressFamily.InterNetwork);dns=2;}catch{dns=-1;}});return true;}
 public override int DnsS(out byte[] ip){ip=dns==2?res.GetAddressBytes():null;return dns;}
 public override void UdpSend(byte[] ip,int port,byte[] d){if(Environment.GetEnvironmentVariable("CWDBG")!=null)Console.WriteLine("  UDP-> "+new IPAddress(ip)+":"+port+" from "+udp.LocalEndPoint+" "+Encoding.ASCII.GetString(d).Replace("\r\n","/"));udp.SendTo(d,new IPEndPoint(new IPAddress(ip),port));}
 public override byte[] UdpRcv(){if(udp.Available==0)return null;var b=new byte[2000];int n=udp.Receive(b);if(Environment.GetEnvironmentVariable("CWDBG")!=null)Console.WriteLine("  UDP<- "+Encoding.ASCII.GetString(b,0,n).Replace("\r\n"," / "));return b.Take(n).ToArray();}
 public override void Open(byte[] ip,int port){tcp=new Socket(AddressFamily.InterNetwork,SocketType.Stream,ProtocolType.Tcp);cr=tcp.BeginConnect(new IPEndPoint(new IPAddress(ip),port),null,null);}
 public override int State(){if(tcp==null)return -1;if(!cr.IsCompleted)return 2;if(!tcp.Connected)return -1;return tcp.Poll(0,SelectMode.SelectRead)&&tcp.Available==0?7:4;}
 public override int Avail(){return Math.Min(60000,tcp.Available);}
 public override byte[] Rcv(int max){int n=Math.Min(max,tcp.Available);if(n==0)return null;var b=new byte[n];tcp.Receive(b);if(Environment.GetEnvironmentVariable("CWDBG")!=null&&((IPEndPoint)tcp.RemoteEndPoint).Port!=80)Console.WriteLine("  TCP<- "+n+" "+Encoding.ASCII.GetString(b,0,Math.Min(n,700)).Replace("\r\n"," / "));return b;}
 public override bool Send(byte[] d){tcp.Send(d);return true;}
 public override void Abort(){if(tcp!=null)tcp.Close();tcp=null;}
}
static class Emu {
 static Z80 cpu=new Z80();static byte[] mem=new byte[65536],vram=new byte[0x20000],vreg=new byte[64],pal=new byte[32],keys=new byte[11];static int vptr,latch=-1,palp;static long busy;
 const int FC=59659;static long nextF=FC;public static int frame;public static double Sec{get{return cpu.Cycles/3579545.0;}}
 static Dictionary<string,int> sym=new Dictionary<string,int>();static Dictionary<string,byte[]> disk=new Dictionary<string,byte[]>();static int dta;static Net net;static string sc;static int fail;static bool api=true,ended;static StringBuilder con=new StringBuilder();static int chg=-1;static long cmdCount;static Stopwatch sw;static int bdosW;
 static int S(string n){return sym[n];}static int M16(int a){return mem[a]|mem[a+1]<<8;}
 static string Str(int a){var s=new StringBuilder();while(mem[a]!=0)s.Append((char)mem[a++]);return s.ToString();}
 static void Check(bool ok,string w){Console.WriteLine((ok?"  ok   ":"  FAIL ")+w);if(!ok)fail++;}
 static void Step(){
  if(cpu.Halted){cpu.Cycles=Math.Max(cpu.Cycles,nextF);}
  if(cpu.Cycles>=nextF&&cpu.IFF){nextF=Math.Max(nextF+FC,cpu.Cycles-FC*3+FC);frame++;int j=M16(0xFC9E)+1;mem[0xFC9E]=(byte)j;mem[0xFC9F]=(byte)(j>>8);for(int q=0;q<11;q++)mem[0xFBE5+q]=(byte)~keys[q];cpu.Halted=false;cpu.Cycles+=700;
   if(sw!=null){double d=Sec-sw.Elapsed.TotalSeconds;if(d>.002)System.Threading.Thread.Sleep((int)(d*1000)+1);}}
  if(cpu.Halted)return;if(cpu.PC==0xFFF0){ended=true;return;}cpu.Step();}
 static bool RunUntil(Func<bool> c,double sec){double e=Sec+sec;int n=0;while(!ended&&Sec<e){Step();if((++n&63)==0&&c())return true;}return c();}
 static void Run(double s){RunUntil(()=>false,s);}
 static void Key(int row,int bit){keys[row]|=(byte)(1<<bit);Run(.12);keys[row]=0;Run(.12);}
 static bool Idle(){return mem[S("sign")]!=1;}
 static string Stage(){return Str(M16(S("stage")));}
 public static int Main(string[] a){
  sc=a[0];foreach(var l in File.ReadAllLines("build/cping.sym")){var m=Regex.Match(l,@"^(\S+?):?\s+EQU\s+0x([0-9A-Fa-f]+)");if(m.Success)sym[m.Groups[1].Value]=Convert.ToInt32(m.Groups[2].Value,16);}
  new Random(5).NextBytes(mem);var b=File.ReadAllBytes("build/CPING.BIN");int st=b[1]|b[2]<<8;Check(b.Length-7==(b[3]|b[4]<<8)-st+1,"BIN の長さ");Array.Copy(b,7,mem,st,b.Length-7);
  if(sc!="nofile")disk["CPING   DAT"]=File.ReadAllBytes("build/CPING.DAT");
  mem[0x2D]=2;mem[0xFAFC]=4;mem[0xFCAF]=0;mem[0xFFE7]=8;mem[0xFFE8]=0;mem[0xFB20]=1;mem[0xF323]=0x34;mem[0xF324]=0x12;mem[0xD600]=0xA5;for(int q=0;q<11;q++)mem[0xFBE5+q]=255;api=sc!="noapi";
  var guard=mem.Skip(0xD600).Take(0x1800).ToArray();
  if(sc=="real"){net=new Real();sw=Stopwatch.StartNew();}else net=new Fake{Sc=sc};if(sc=="nowifi")net.My=new byte[4];
  cpu.ReadHook=x=>mem[x];cpu.WriteHook=(x,v)=>mem[x]=v;cpu.In=In;cpu.Out=Out;cpu.Trap=Bios;cpu.SP=0x8FF0;cpu.Push(0xFFF0);cpu.PC=(ushort)(b[5]|b[6]<<8);cpu.IFF=true;
  if(sc=="nofile"){RunUntil(()=>ended,5);Check(ended&&con.ToString().Contains("CPING.DAT ?"),"絵のファイルがなければ、そう出して BASIC に戻る");return fail;}
  Check(RunUntil(()=>mem[S("sign")]==1,8),"絵を読み込んで測定が始まる ("+Sec.ToString("0.0")+" 秒)");
  if(sc=="hang"){Run(6);keys[7]=4;Check(RunUntil(Idle,3)&&Stage()=="STOPPED","測定中に ESC でやめられる");keys[7]=0;Run(.3);Check(!ended,"ESC で測定をやめてもアプリは終わらない");Quit(guard);return fail;}
  double ts=Sec;bool mid=false;while(!Idle()&&Sec<ts+90){Run(.1);if(!mid&&Stage()=="UP"&&(sc=="ok")){Run(2);mid=true;Shot("測定中");}}
  Console.WriteLine("  測定 "+(Sec-ts).ToString("0.0")+" 秒、最後の段階 "+Stage()+"  下り "+M16(S("r_down"))/10.0+" 上り "+M16(S("r_up"))/10.0+" KB/s  応答 "+M16(S("p_ms"))+"ms 損失 "+mem[S("p_loss")]+"% 本数 "+mem[S("p_bars")]);
  switch(sc){
   case "ok":Check(Stage()=="DONE","測定が最後まで通る");Check(Math.Abs(M16(S("r_down"))-300)<=8,"下りが 30.0 KB/s の前後");Check(Math.Abs(M16(S("r_up"))-180)<=8,"上りが 18.0 KB/s の前後");
    Check(Math.Abs(M16(S("p_ms"))-50)<=8&&mem[S("p_loss")]==0&&mem[S("p_bars")]==4,"応答 50 ms 前後・損失 0%・4 本");Check(Str(S("rname"))=="ACME AX3000","ルーターの機種 "+Str(S("rname")));Check(Str(S("ip_wan"))=="203.0.113.25"&&Str(S("srvname"))=="TOKYO","外部 IP と測定拠点");
    Run(3);Check(disk.ContainsKey("CPING   LOG")&&disk["CPING   LOG"].Length==101&&disk["CPING   LOG"][4]==1,"履歴のファイルができる");Shot("結果");
    {long c0=cmdCount;int s0=mem[S("acnt")];double t=Sec;int f0=frame;int steps=0,last=s0;while(Sec<t+2){Run(.005);if(mem[S("acnt")]!=last){steps+=(byte)(mem[S("acnt")]-last);last=mem[S("acnt")];}}Console.WriteLine("  動き: 1 秒に "+(steps/2/2.0)+" こま (目安)");Check(steps/4.0>=10,"動きが 1 秒に 10 こま以上");}
    Key(3,6);Check(mem[S("hide_ip")]==1,"I で外部 IP を隠す");Shot("IP非表示");Key(3,6);
    ((Fake)net).DownKB=12;((Fake)net).UpKB=9;for(int i=0;i<8;i++){if(i==1){((Fake)net).DownKB=150;((Fake)net).UpKB=40;}if(i>1){((Fake)net).DownKB=20+i*2;((Fake)net).UpKB=10+i;}Key(8,0);RunUntil(Idle,60);if(i==1)Check(Math.Abs(M16(S("r_down"))-1500)<60,"100 KB/s を超えても測れる ("+M16(S("r_down"))/10.0+")");}
    Check(mem[S("nrec")]==8,"履歴は 8 回まで");Run(1);Key(3,5);Run(1.5);Check(mem[S("page")]==1,"H で履歴");Shot("履歴");Key(3,5);Check(mem[S("page")]==0,"もう一度 H で戻る");
    Key(3,1);Run(12);Check(mem[S("page")]==2&&Enumerable.Range(0,5).All(i=>mem[S("d_res")+i]==1),"D の診断がすべて OK");Shot("診断OK");Key(7,2);Check(mem[S("page")]==0&&!ended,"ESC で街に戻る");Run(.5);Run(1);Shot("結果2");break;
   case "loss":Check(Stage()=="DONE"&&mem[S("p_loss")]>=20&&mem[S("p_loss")]<=30&&mem[S("p_bars")]<=2&&mem[S("rhave")]==0,"損失と遅れで本数が減り、機種がわからなくても続く");Shot("損失");Key(3,5);Run(.3);Shot("履歴-悪い回");Check(mem[S("page")]==1,"H で履歴");Key(3,5);break;
   case "nowifi":Check(mem[S("sign")]==2&&Stage()=="NO WI-FI","Wi-Fi がないと知らせる");Diag("21111".Replace('1','3'));break;
   case "noapi":Check(mem[S("sign")]==2&&Stage()=="NO UNAPI","UNAPI がないと知らせる");Key(5,4);Run(1);Check(mem[S("page")]==3&&!ended,"UNAPI なしの見張りでも止まらない");Key(7,2);Diag("23333");break;
   case "nodns":Check(Stage()=="NG DNS","名前解決の失敗を知らせる");Shot("異常");Diag("11123");break;
   case "noext":Diag("11233");break;
   case "noserver":Check(Stage()=="NG SERV","測定先の失敗を知らせる");Diag("11112");break;
   case "watch":Key(5,4);{double w=Sec;Fake.OutFrom=w+40;Fake.OutTo=w+52.5;Run(75);Console.WriteLine("  途切れ "+M16(S("w_cuts"))+" 最長 "+M16(S("w_max"))+" s 棒 "+mem[S("w_ncol")]+" "+mem[S("w_hour")]+":"+mem[S("w_min")]+":"+mem[S("w_sec")]);Check(M16(S("w_cuts"))==1&&M16(S("w_max"))>=12&&M16(S("w_max"))<=13&&mem[S("w_state")]==0,"12.5 秒の途切れを 1 回と数える");
     Check(mem[S("w_min")]==1&&Math.Abs(mem[S("w_sec")]-15)<=1,"時計が合っている");Shot("見張り");Fake.OutFrom=w+600;Fake.OutTo=w+640;Run(1240-75);Check(mem[S("w_ncol")]==118&&M16(S("w_cuts"))==2,"20 分を超えても続く (途切れ 2 回)");Check(Math.Abs(M16(S("w_sum"))+65536*M16(S("w_sum")+2)-50*M16(S("w_cnt")))<8*M16(S("w_cnt")),"見張りの平均が 50 ms 前後 ("+(M16(S("w_sum"))+65536*M16(S("w_sum")+2))/M16(S("w_cnt"))+")");Shot("見張り20分");Key(5,4);Check(mem[S("page")]==0,"W で戻る");}
    disk["AIRDESK REQ"]=Encoding.ASCII.GetBytes("AIRDESK 77 QUIT\r\n");Check(RunUntil(()=>ended,6),"ランチャーからの終了の依頼で終わる");Check(Encoding.ASCII.GetString(disk["AIRDESK STS"])=="AIRDESK 77 OK\r\n","依頼に OK と答える");Finish(guard);return fail;
   case "real":Check(Stage()=="DONE","本当の回線で最後まで通る");Check(Str(S("ip_wan")).Length>=7,"外部 IP が取れた (値は出さない)");Console.WriteLine("  機種 "+Str(S("rname"))+" / 拠点 "+Str(S("srvname")));Check(mem[S("rhave")]==1,"ルーターの機種が取れた");Diag("11111");Key(5,4);Run(12);Check(M16(S("w_cnt"))>=10&&M16(S("w_cuts"))==0,"見張りの PING が返る ("+M16(S("w_cnt"))+" 回)");Key(7,2);break;}
  Quit(guard);return fail;}
 static void Diag(string want){Key(3,1);RunUntil(()=>Enumerable.Range(0,5).All(i=>mem[S("d_res")+i]!=0),40);Run(.5);string g=string.Concat(Enumerable.Range(0,5).Select(i=>mem[S("d_res")+i].ToString()));Check(g==want,"診断 "+g+" (1 OK 2 NG 3 飛ばした)");Shot("診断");Key(3,1);Check(mem[S("page")]==0,"D で戻る");}
 static void Quit(byte[] g){Key(7,2);RunUntil(()=>ended,2);Finish(g);}
 static void Finish(byte[] g){if(!ended){var h=new Dictionary<string,int>();for(int i=0;i<200000;i++){Step();var k=sym.Where(x=>x.Value<=cpu.PC&&x.Value>=0x9000).OrderByDescending(x=>x.Value).FirstOrDefault().Key;if(i%50==0&&k!=null){int c;h.TryGetValue(k,out c);h[k]=c+1;}}Console.WriteLine("  いま: "+string.Join(" ",h.OrderByDescending(x=>x.Value).Take(12).Select(x=>x.Key+"="+x.Value))+" page="+mem[S("page")]+" kl="+mem[S("klatch")]+" kp="+mem[S("kprev")]);}Check(ended&&chg==0,"BASIC の画面に戻って終わる");Check(cpu.SP==0x8FF0,"スタックがずれていない");Check(M16(0xF323)==0x1234,"ディスクエラーの口を元に戻す");int bad=0;for(int i=0;i<g.Length;i++)if(mem[0xD600+i]!=g[i]&&!(0xD600+i>=0xF000))bad++;Check(bad==0,"D600h より上 (BASIC の場所) を壊さない");Console.WriteLine(fail==0?"PASS "+sc:"FAILED "+sc);}
 static bool Bios(ushort pc){
  if(pc>=0x200&&pc!=0xF37D&&pc!=0xFFCA)return false;
  switch(pc){
   case 0x5F:chg=cpu.A;cpu.IFF=true;break;case 0xA2:con.Append((char)cpu.A);break;case 0x156:break;
   case 0x141:cpu.A=(byte)~keys[cpu.A];cpu.C=0x55;cpu.Cycles+=60;break;
   case 0xFFCA:if(cpu.DE!=0x2222)throw new Exception("EXTBIO");if(Encoding.ASCII.GetString(mem,0xF847,7)!="TCP/IP\0")throw new Exception("ARG");if(cpu.A==0){if(api)cpu.B++;}else{cpu.A=1;cpu.B=0xFF;cpu.HL=0x4100;}break;
   case 0x1C:if(cpu.IX!=0x4100||cpu.IY>>8!=1)throw new Exception("CALSLT IX="+cpu.IX.ToString("X"));Unapi();cpu.IFF=false;break;
   case 0xF37D:Bdos();break;
   default:throw new Exception("知らない BIOS "+pc.ToString("X4"));}
  cpu.PC=cpu.Pop();return true;}
 static byte[] Get(int a,int n){return mem.Skip(a).Take(n).ToArray();}
 static void IpOut(byte[] i){cpu.L=i[0];cpu.H=i[1];cpu.E=i[2];cpu.D=i[3];}
 static void Unapi(){cpu.Cycles+=900;byte r=0;int hl=cpu.HL,de=cpu.DE;byte fn=cpu.A,bb=cpu.B;cpu.IX=0xDEAD;cpu.IY=0xBEEF;
  switch(fn){
   case 2:IpOut(bb==1?net.My:bb==3?net.Mask:bb==4?net.Gw:bb==5?net.Dns:new byte[4]);break;
   case 3:cpu.B=(byte)(net.My[0]==0?0:2);break;
   case 4:if(mem[hl+4]!=255||M16(hl+9)!=32)throw new Exception("PING の引数");net.Ping(Get(hl,4),M16(hl+5),M16(hl+7));break;
   case 5:{var e=net.Echo();if(e==null)r=3;else{mem[hl+5]=(byte)e[0];mem[hl+6]=(byte)(e[0]>>8);mem[hl+7]=(byte)e[1];mem[hl+8]=(byte)(e[1]>>8);}break;}
   case 6:net.DnsQ(Str(hl));cpu.B=0;break;
   case 7:{byte[] ip;int s=net.DnsS(out ip);if(s<0){r=8;cpu.B=3;}else{cpu.B=(byte)s;if(s==2)IpOut(ip);}break;}
   case 8:cpu.B=1;break;case 9:break;
   case 11:net.UdpSend(Get(de,4),M16(de+4),Get(hl,M16(de+6)));break;
   case 12:{var d=net.UdpRcv();if(d==null)r=3;else{Array.Copy(d,0,mem,hl,Math.Min(d.Length,de));cpu.BC=(ushort)d.Length;}break;}
   case 13:if(mem[hl+10]!=0||M16(hl+6)!=0xFFFF)throw new Exception("TCP の引数");net.Open(Get(hl,4),M16(hl+4));cpu.B=2;break;
   case 15:net.Abort();break;
   case 16:{int s=net.State();if(s<0){r=11;break;}cpu.B=(byte)s;cpu.HL=(ushort)(s>=4?net.Avail():0);cpu.IX=(ushort)net.Free();break;}
   case 17:cpu.Cycles+=hl*12;if(!net.Send(Get(de,hl)))r=13;break;
   case 18:{int s=net.State();if(s<0){r=11;break;}var d=net.Rcv(hl);if(d==null){cpu.BC=0;break;}cpu.Cycles+=d.Length*18;Array.Copy(d,0,mem,de,d.Length);cpu.BC=(ushort)d.Length;break;}
   case 29:break;default:throw new Exception("UNAPI "+fn);}
  cpu.A=r;}
 static void Bdos(){int de=cpu.DE,n=cpu.HL;string nm=Encoding.ASCII.GetString(mem,de+1>65524?0:de+1,11);cpu.Cycles+=3000;
  switch(cpu.C){
   case 0x0F:cpu.A=(byte)(disk.ContainsKey(nm)?0:255);break;case 0x10:cpu.A=0;break;case 0x16:disk[nm]=new byte[0];cpu.A=0;break;case 0x1A:dta=de;break;
   case 0x26:{int p=M16(de+33);var f=disk[nm];Array.Resize(ref f,Math.Max(f.Length,p+n));Array.Copy(mem,dta,f,p,n);disk[nm]=f;bdosW++;cpu.A=0;break;}
   case 0x27:{int p=M16(de+33)|mem[de+35]<<16;var f=disk[nm];int k=Math.Max(0,Math.Min(n,f.Length-p));Array.Copy(f,p,mem,dta,k);p+=k;mem[de+33]=(byte)p;mem[de+34]=(byte)(p>>8);mem[de+35]=(byte)(p>>16);cpu.HL=(ushort)k;cpu.A=(byte)(k==n?0:1);cpu.Cycles+=k*40;break;}
   case 0x2A:cpu.HL=2026;cpu.D=12;cpu.E=31;break;case 0x2C:{int t=(int)Sec+85400;cpu.H=(byte)(t/3600%24);cpu.L=(byte)(t/60%60);cpu.D=(byte)(t%60);cpu.E=0;break;}
   case 0x6F:cpu.B=2;break;case 0x5F:break;default:throw new Exception("BDOS "+cpu.C.ToString("X2"));}
  cpu.IX=0x1111;cpu.IY=0x2222;}
 static byte In(byte p){if(p==0x99){latch=-1;int s=vreg[15]&15;if(s==2)return (byte)(0x80|(cpu.Cycles<busy?1:0));return 0;}return 0xFF;}
 static void Out(byte p,byte v){
  if(p==0x98){int page=(vreg[2]>>5)&1;if(vptr>>16==page&&(vptr&0xFFFF)<0xD400)throw new Exception("表示中のページに CPU で書いた");vram[vptr]=v;vptr=(vptr&0x1C000)|((vptr+1)&0x3FFF);if((vptr&0x3FFF)==0){int h=((vreg[14]&7)+1)&7;vreg[14]=(byte)h;vptr=h<<14;}}
  else if(p==0x99){if(latch<0){latch=v;return;}if((v&0x80)!=0)Reg(v&63,(byte)latch);else vptr=(vreg[14]&7)<<14|(v&63)<<8|latch;latch=-1;}
  else if(p==0x9A)pal[palp++&31]=v;else if(p==0x9B){int r=vreg[17]&63;Reg(r,v);if((vreg[17]&0x80)==0)vreg[17]=(byte)(r+1);}}
 static int hx,hy,hw,hh,hi;static bool hc;static int R16(int r,int m){return(vreg[r]|vreg[r+1]<<8)&m;}
 static int Dot(int x,int y){int b=vram[(y*256+(x>>1))&0x1FFFF];return(x&1)==0?b>>4:b&15;}
 static void PS(int x,int y,int c){if(x<0||x>511||y<0||y>511)throw new Exception("画面の外 "+x+","+y+" 戻り先 "+M16(cpu.SP+4).ToString("X4"));int a=y*256+(x>>1);vram[a]=(byte)((x&1)==0?(vram[a]&15)|c<<4:(vram[a]&0xF0)|c);}
 static void HB(byte v){if(hi>=hw/2*hh)throw new Exception("HMMC の送りすぎ");PS(hx+hi%(hw/2)*2,hy+hi/(hw/2),v>>4);PS(hx+hi%(hw/2)*2+1,hy+hi/(hw/2),v&15);hi++;if(hi==hw/2*hh)hc=false;}
 static void Reg(int r,byte v){vreg[r]=v;if(r==16)palp=(v&15)*2;if(r==44&&hc)HB(v);if(r!=46)return;
  if(cpu.Cycles<busy)throw new Exception("コマンドの途中で次を出した");if(hc)throw new Exception("HMMC が終わっていない");cmdCount++;
  int sx=R16(32,511),sy=R16(34,1023),dx=R16(36,511),dy=R16(38,1023),w=R16(40,1023),h=R16(42,1023),c=vreg[44];
  if(v!=0x70&&(w==0||h==0))throw new Exception("大きさ 0 のコマンド");if((v>>4)>=12&&((dx|w|sx)&1)!=0)throw new Exception("奇数の x");long t=0;
  switch(v){
   case 0x80:for(int j=0;j<h;j++)for(int i=0;i<w;i++)PS(dx+i,dy+j,c&15);t=w*h*20;break;
   case 0x98:for(int j=0;j<h;j++)for(int i=0;i<w;i++){int d=Dot(sx+i,sy+j);if(d!=0)PS(dx+i,dy+j,d);}t=w*h*25;break;
   case 0xD0:for(int j=0;j<h;j++)for(int i=0;i<w;i++)PS(dx+i,dy+j,Dot(sx+i,sy+j));t=w/2*h*16;break;
   case 0xF0:hx=dx;hy=dy;hw=w;hh=h;hi=0;hc=true;HB((byte)c);break;
   case 0x70:{int g=vreg[45],e=0,x=dx,y=dy;for(int i=0;i<=w;i++){PS(x,y,c&15);if((g&1)!=0){y+=(g&8)!=0?-1:1;e+=h;if(2*e>=w){x+=(g&4)!=0?-1:1;e-=w;}}else throw new Exception("LINE");}t=w*25;break;}
   default:throw new Exception("VDP "+v.ToString("X2"));}
  busy=cpu.Cycles+t;}
 static void Shot(string n){using(var bmp=new Bitmap(1024,848)){for(int y=0;y<848;y++)for(int x=0;x<1024;x++){int c=Dot(x/2,y/4);double k=y%4==3?.7:1;bmp.SetPixel(x,y,Color.FromArgb((int)((pal[c*2]>>4)*255/7*k),(int)(pal[c*2+1]*255/7*k),(int)((pal[c*2]&7)*255/7*k)));}bmp.Save("build/shot-"+sc+"-"+n+".png",ImageFormat.Png);}}
}
