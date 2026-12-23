import cairocffi as cairo, math
S=1024
def draw(path):
    surf=cairo.ImageSurface(cairo.FORMAT_RGB24,S,S); c=cairo.Context(surf)
    g=cairo.LinearGradient(0,0,S,S); g.add_color_stop_rgb(0,0x14/255,0x29/255,0x6B/255); g.add_color_stop_rgb(1,0x4B/255,0x23/255,0x86/255)
    c.set_source(g); c.paint()
    # delikatna poświata za głową
    rg=cairo.RadialGradient(512,560,100,512,560,520); rg.add_color_stop_rgba(0,0.35,0.66,1,0.28); rg.add_color_stop_rgba(1,0.35,0.66,1,0)
    c.set_source(rg); c.paint()
    def ell(cx,cy,rx,ry,col,rot=0):
        c.save(); c.translate(cx,cy); c.rotate(rot); c.scale(rx,ry); c.arc(0,0,1,0,2*math.pi); c.restore(); c.set_source_rgb(*col); c.fill()
    black=(0.07,0.07,0.09); white=(0.97,0.97,0.96)
    # uszy
    ell(300,300,112,112,black); ell(724,300,112,112,black)
    # głowa
    ell(512,575,345,315,white)
    # łaty oczu
    ell(388,545,118,142,black,math.radians(28)); ell(636,545,118,142,black,-math.radians(28))
    # ekrany-oczy
    for cx in (392,632):
        cy=548
        ell(cx,cy,80,80,(0.04,0.06,0.14))
        ell(cx,cy,64,64,(0x3B/255,0x8F/255,0xC4/255))
        ell(cx,cy,44,44,(0x5A/255,0xA9/255,1))
        ell(cx,cy,30,30,(0.02,0.02,0.04))
        ell(cx-26,cy-28,15,15,white); ell(cx+20,cy+18,6,6,white)
    # nos i buzia
    c.move_to(476,690); c.curve_to(476,676,548,676,548,690); c.curve_to(548,716,526,730,512,730); c.curve_to(498,730,476,716,476,690); c.close_path(); c.set_source_rgb(*black); c.fill()
    c.set_line_width(14); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_source_rgb(*black)
    c.move_to(512,730); c.line_to(512,752); c.stroke()
    c.arc(486,752,26,0.15*math.pi,0.85*math.pi); c.stroke()
    c.arc(538,752,26,0.15*math.pi,0.85*math.pi); c.stroke()
    # rumieńce
    for bx in (300,724):
        c.save(); c.translate(bx,700); c.scale(52,28); c.arc(0,0,1,0,2*math.pi); c.restore(); c.set_source_rgba(1,0.45,0.6,0.45); c.fill()
    surf.write_to_png(path)
draw('icon1024.png')
from PIL import Image
im=Image.open('icon1024.png').convert('RGB')
for s in (180,192,512):
    im.resize((s,s),Image.LANCZOS).save(f'icon{s}.png',optimize=True)
# podgląd jak na iPhone: zaokrąglony kwadrat na tle
from PIL import ImageDraw
bg=Image.new('RGB',(520,300),(30,32,40)); 
for i,s in enumerate((180,120)):
    ic=im.resize((s,s),Image.LANCZOS); m=Image.new('L',(s,s),0); ImageDraw.Draw(m).rounded_rectangle([0,0,s-1,s-1],radius=int(s*0.225),fill=255)
    x=60+i*260; bg.paste(ic,(x,40+(180-s)//2),m)
d=ImageDraw.Draw(bg)
from PIL import ImageFont
f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',18)
d.text((150,250),'Panda',fill=(235,235,240),font=f,anchor='mm'); d.text((380,250),'Panda',fill=(235,235,240),font=f,anchor='mm')
bg.save('ikona_podglad.png')
import os; print({f:os.path.getsize(f) for f in os.listdir('.') if f.startswith('icon')})
