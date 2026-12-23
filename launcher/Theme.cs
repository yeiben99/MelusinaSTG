using System;
using System.IO;
using System.Linq;
using System.Windows.Forms;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Reflection;

namespace MelusinaSTG {
sealed partial class Launcher {
    const int W=960,H=676;
    float scale=1;
    static Color Hex(int rgb){return Color.FromArgb(255,Color.FromArgb(rgb));}
    static readonly Color Night=Hex(0x080f1c), Ice=Hex(0xe4f1ff), Steel=Hex(0x9fb3ce),
        Cyan=Hex(0x60e4e6), Copper=Hex(0xffa77e), Mint=Hex(0x80e5b3), Line=Hex(0x263953);
    static readonly Bitmap Logo=ResourceImage("Naious.png"), Station=ResourceImage("Melusina.png");
    static readonly Bitmap[] Drives={Artwork.Floppy(0),Artwork.Floppy(1)};
    static Bitmap ResourceImage(string name) {
        using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
        using(var img=new Bitmap(s)){
            var result=new Bitmap(img);
            if(name=="Melusina.png"){
                int span=result.Width/4;
                for(int x=0;x<span;x++){
                    double t=(double)x/span, fade=t*t*(3-2*t);
                    for(int y=0;y<result.Height;y++){
                        var c=result.GetPixel(x,y);
                        result.SetPixel(x,y,Color.FromArgb((int)(c.A*fade),c));
                    }
                }
            }
            return result;
        }
    }
    int Unit(int n){return (int)Math.Round(n*scale);}
    Rectangle Box(int x,int y,int w,int h){return new Rectangle(Unit(x),Unit(y),Unit(w),Unit(h));}
    void Label(Graphics g,string value,Rectangle bounds,float size,Color color,
               bool bold=false,bool center=true,bool mono=false) {
        using(var brush=new SolidBrush(color))
        using(var fmt=new StringFormat(StringFormat.GenericTypographic)){
            fmt.Alignment=center?StringAlignment.Center:StringAlignment.Near;
            fmt.LineAlignment=StringAlignment.Center;
            fmt.FormatFlags=StringFormatFlags.NoWrap;
            fmt.Trimming=StringTrimming.EllipsisCharacter;
            string face=mono?"Consolas":"Segoe UI";
            float pixels=size*scale;
            while(true){
                using(var font=new Font(face,pixels,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel)){
                    if(pixels<=13*scale || g.MeasureString(value,font,10000,fmt).Width<bounds.Width) {
                        g.DrawString(value,font,brush,bounds,fmt);
                        return;
                    }
                }
                pixels-=.5f*scale;
            }
        }
    }
    static void Fill(Graphics g,Rectangle bounds,Color c) {
        using(var brush=new SolidBrush(c))g.FillRectangle(brush,bounds);
    }
    static void Frame(Graphics g,Rectangle area,int notch,Color fill,Color border) {
        int l=area.Left,t=area.Top,r=area.Right-1,b=area.Bottom-1;
        Point[] p={new Point(l+notch,t),new Point(r,t),new Point(r,b-notch),
                   new Point(r-notch,b),new Point(l,b),new Point(l,t+notch)};
        using(var brush=new SolidBrush(fill))g.FillPolygon(brush,p);
        using(var pen=new Pen(border))g.DrawPolygon(pen,p);
    }
    void Configure(Button b,int x,int y,int w,int h,Action action){
        b.Bounds=Box(x,y,w,h);
        b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;
        b.Cursor=Cursors.Hand;b.BackColor=Night;b.ForeColor=Night;
        b.Click+=(sender,e)=>action();
        b.Paint+=(sender,e)=>{
            var g=e.Graphics;
            g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
            bool hover=b.Enabled && b.ClientRectangle.Contains(b.PointToClient(Cursor.Position));
            bool primary=b==start,link=b==folder||b==languageButton||b==back;
            g.Clear(link?Night:primary?Night:Hex(0x101e31));
            var area=b.ClientRectangle;
            if(primary) {
                Frame(g,area,Unit(10),b.Enabled?(hover?Hex(0xa6fbfa):Cyan):Hex(0x19283b),
                    b.Enabled?Hex(0xa0faff):Hex(0x304560));
                if(busy)Fill(g,Box(10,50,306*percent/100,3),Cyan);
            } else if(!link) {
                Frame(g,area,Unit(7),hover?Hex(0x274562):Hex(0x172b43),hover?Cyan:Hex(0x37536e));
            }
            Color ink=primary?(b.Enabled?Night:busy?Ice:Steel):link?(hover?Cyan:Steel):Ice;
            Label(g,b.Text,area,primary?21:link?16:17,ink,!link);
            if(b.Focused && b.Enabled){
                area.Inflate(-Unit(5),-Unit(5));
                using(var pen=new Pen(primary?Hex(0x297073):Cyan){DashStyle=DashStyle.Dot})
                    g.DrawRectangle(pen,area);
            }
        };
        Controls.Add(b);
    }
    void Header(Graphics g){
        var area=Box(0,0,W,211);
        using(var bg=new LinearGradientBrush(area,Hex(0x040915),Hex(0x102440),90))g.FillRectangle(bg,area);
        var random=new Random(68000);
        for(int i=0;i<340;i++){
            int x=random.Next(W),y=random.Next(211),d=i%13==0?2:1;
            Fill(g,Box(x,y,d,d),Color.FromArgb(random.Next(55,195),Ice));
        }
        g.InterpolationMode=InterpolationMode.NearestNeighbor;
        g.PixelOffsetMode=PixelOffsetMode.Half;
        var state=g.Save();
        g.SetClip(area);
        g.DrawImage(Station,Box(464,-14,496,270));
        using(var blend=new LinearGradientBrush(Box(0,160,W,52),Color.Transparent,Night,90f))
            g.FillRectangle(blend,Box(0,160,W,52));
        g.Restore(state);
        g.DrawImage(Logo,Box(52,35,380,119));
        g.PixelOffsetMode=PixelOffsetMode.Default;
        Label(g,"M E L U S I N A  S T G   by yeiben99",Box(46,8,388,26),14,Cyan,true,true,true);
        Label(g,"SHARP X68000    •    EXACT    •    1990",Box(40,158,400,28),16,Ice,true,true,true);
        Fill(g,Box(44,210,872,1),Line);
    }
    void Drive(Graphics g,int id) {
        int x=44+438*id;
        Color accent=id==0?Cyan:Copper;
        bool selected=files[id]!=null,valid=Installed||selected;
        Frame(g,Box(x,269,434,217),Unit(12),Hex(0x101e31),valid?accent:Hex(0x314962));
        Fill(g,Box(x+16,269,72,3),accent);
        int dy=Installed?24:0;
        g.DrawImage(Drives[id],Box(x+18,289+dy,110,110));
        Label(g,T(1)+" "+id,Box(x+142,285+dy,260,42),29,Ice,true,false);
        Fill(g,Box(x+144,344+dy,8,8),valid?Mint:Steel);
        Label(g,T(Installed?4:selected?3:2),Box(x+162,332+dy,240,31),17,valid?Mint:Steel,false,false);
        string info=selected?Path.GetFileName(files[id]):"XDF  /  2HD  /  1,232 KiB";
        Label(g,info,Box(x+143,366+dy,275,29),15,Steel,false,false,!selected);
    }
    protected override void OnPaint(PaintEventArgs e) {
        var g=e.Graphics;
        g.Clear(Night);
        g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
        Header(g);
        Label(g,T(Installed?12:busy?Phase():0),Box(42,214,876,50),20,Ice,true);
        Drive(g,0);Drive(g,1);
        string status=issue>=0?T(issue):busy?"":Installed?"NAIOUS   /   WINDOWS  x64":
            Both?T(11):files.Any(s=>s!=null)?T(28):T(10);
        Label(g,status,Box(40,491,880,33),17,issue>=0?Hex(0xff9595):Both?Mint:Steel);
        if(!Installed&&!busy)Label(g,T(localTools?24:23),Box(35,518,890,25),14,Steel);
        Fill(g,Box(44,617,872,1),Line);
    }
}
}
