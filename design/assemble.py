"""Rebuild full-size design references from the included independent layers."""
from pathlib import Path
import math
from PIL import Image,ImageDraw,ImageFilter,ImageFont
root=Path(__file__).resolve().parents[1]
A=root/'Assets'
def font(size):
    for path in ['C:/Windows/Fonts/segoeuil.ttf','/System/Library/Fonts/Supplemental/Arial.ttf','DejaVuSans.ttf']:
        try:return ImageFont.truetype(path,size*2)
        except OSError:pass
    raise RuntimeError('A TrueType font is required')
def assemble(extreme):
    im=Image.open(A/'housing.png').convert('RGBA');d=ImageDraw.Draw(im)
    def place(name,x,y,w=None,h=None):
        tile=Image.open(A/(name+'.png')).convert('RGBA')
        if w is not None:tile=tile.resize((int(w*2),int(h*2)),Image.Resampling.LANCZOS)
        im.alpha_composite(tile,(int(x*2),int(y*2)))
    def label(name,x,y):
        tile=Image.open(A/('legend'+name+'.png'));im.alpha_composite(tile,(int(x*2-tile.width/2),int(y*2-tile.height/2)))
    def text(x,y,s,size=24,color='#b0eae4'):
        d.text((x*2,y*2),s,anchor='mm',font=font(size),fill=color)
    place('brand',89,54,304,29);place('wordmark',509,54,350,29)
    place('nav',987,43,324,52);place('savekey',1325,43,79,52);place('bypasskey'+('on' if extreme else ''),1418,42,121,54)
    for x,direction in [(1019,-1),(1282,1)]:
        d.polygon([(2*x,120),(2*x,156),(2*(x+direction*10),138)],fill='#dce2e1')
    text(1149,69,'NULL FIELD',19,'#e1e6e5');text(1478,69,'BYPASS',18)
    d.line([(2708,114),(2742,114),(2754,126),(2754,162),(2708,162),(2708,114)],width=3,fill='#dce2e1')
    d.rectangle((2716,116,2736,130),outline='#dce2e1',width=3);d.rectangle((2716,142,2744,160),outline='#dce2e1',width=3)
    y0=884 if extreme else 648
    for i in range(160):
        a=i*math.tau/160
        for j in range(1,93):
            t=j/92;r=t*(.56+.44*t);angle=a+.54*t+.29*math.sin(3*a+7*t)
            x=777+math.cos(angle)*r*330;y=y0+math.sin(angle)*r*454-(y0-500)*r
            if 526<x<1028 and 151<y<886:
                intensity=int(92+110*(1-t));size=3.9-1.6*t
                d.ellipse((2*x,2*y,2*x+size,2*y+size),fill=(int(intensity*.64),intensity,int(intensity*.97)))
    for i,(name,x,y,diam,v,maxv,unit,ly,vy) in enumerate([
        ('gravity',269,469,456,35,100,'%',737,797),('pull',1191,274,136,7,24,' st',184,352),('eventhorizon',1434,274,136,40,100,'%',184,352),
        ('mass',1146,516,116,30,100,'%',440,589),('time',1320,516,116,2.5,12,' s',440,589),('motion',1191,767,136,20,100,'%',678,845),('mix',1434,767,136,50,100,'%',678,845)]):
        if extreme:v=maxv
        radius=diam/2-(11 if i==0 else 5);cap=2*(radius-(18 if i==0 else 5))
        place('gravitycap' if i==0 else 'smallcap',x-cap/2,y-cap/2,cap,cap)
        box=tuple(round(n*2) for n in (x-radius,y-radius,x+radius,y+radius))
        fraction=math.log(v/.1)/math.log(120) if i==4 else v/maxv
        angle=130+280*fraction;thickness=24 if i==0 else 10
        d.arc(box,130,410,fill='#273437',width=thickness);d.arc(box,130,angle,fill='#aef2eb',width=thickness)
        direction=math.radians(angle);pts=[(2*(x+math.cos(direction)*cap*l),2*(y+math.sin(direction)*cap*l)) for l in [.27,.44]]
        d.line(pts,fill='#aef2eb',width=10 if i==0 else 5)
        label(name,x,ly);text(x,vy,('↓' if i==1 else '')+(f'{v:.1f}' if i==4 else str(v))+unit,46 if i==0 else 28)
    label('freeze',1486,441);place('freezekey'+('on' if extreme else ''),1427,492,124,57)
    text(1463 if extreme else 1504,521,'ON' if extreme else 'OFF',17)
    x=1520 if extreme else 1458;d.ellipse(((x-16)*2,504*2,(x+16)*2,538*2),fill='#b1f8f2' if extreme else '#939d9f')
    im.convert('RGB').resize((2304,1440),Image.Resampling.LANCZOS).save(root/'design'/('reference-extreme.png' if extreme else 'reference-default.png'))
assemble(False);assemble(True)

