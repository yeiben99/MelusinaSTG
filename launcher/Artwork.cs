using System;
using System.Drawing;

namespace MelusinaSTG {
internal static class Artwork {
    // The empty drives use a hand-drawn 5.25-inch disk with a printed index.
    internal static Bitmap Floppy(int id) {
        var bmp=new Bitmap(94,94);
        using(var g=Graphics.FromImage(bmp)) {
            Action<int,int,int,int,int> rect=(x,y,w,h,c)=>{
                using(var brush=new SolidBrush(Color.FromArgb(255,Color.FromArgb(c))))g.FillRectangle(brush,x,y,w,h);
            };
            Action<int,int,int,int> circle=(x,y,r,c)=>{
                for(int v=-r;v<=r;v++){
                    int u=(int)Math.Sqrt(r*r-v*v);
                    rect(x-u,y+v,u*2+1,1,c);
                }
            };
            int accent=id==0?0x55e6e5:0xff9967;
            rect(6,5,84,86,0x060c18);rect(4,3,84,86,0x121e32);
            rect(5,3,82,1,0x788da6);rect(4,4,1,83,0x52667e);
            rect(6,5,80,81,0x2c3c52);
            for(int y=7;y<86;y+=3)rect(6,y,80,1,0x28384d);
            rect(83,18,6,6,0x0b1628);rect(83,24,5,1,0x677a95);
            rect(10,8,66,21,0x101b2c);rect(11,8,65,20,0xdbe3e7);
            rect(11,8,65,4,accent);rect(11,12,65,1,0x314759);
            rect(15,17,29,2,0x263346);rect(15,22,35,1,0x798692);
            for(int k=0;k<4;k++)rect(47+k*2,17,1,2,0x52657a);
            rect(58,8,18,20,accent);
            if(id==0){rect(62,12,10,12,0x17253b);rect(65,14,4,8,accent);}
            else{rect(66,12,3,12,0x17253b);rect(64,14,2,2,0x17253b);rect(63,22,9,2,0x17253b);}
            circle(46,47,15,0x506075);circle(46,46,15,0x0a1221);
            circle(46,46,12,0x909db2);circle(46,46,11,0xd1d8dd);
            circle(46,46,9,0x788599);circle(46,46,8,0x0a1729);
            circle(64,41,2,0x0b1425);
            rect(41,68,10,11,0x172535);circle(46,68,5,0x0a111f);circle(46,79,5,0x0a111f);
            rect(41,68,11,12,0x0a111f);rect(44,68,1,12,0x536076);
            for(int k=0;k<3;k++)rect(11+k*5,80,3,2,accent);
        }
        return bmp;
    }
}
}
