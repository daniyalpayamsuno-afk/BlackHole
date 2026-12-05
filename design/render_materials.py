"""Original raster materials and separate faceplates, generated at twice the reference scale."""
from pathlib import Path
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Assets'
OUT.mkdir(exist_ok=True)
S=2
rng=np.random.default_rng(312)
def metal(w,h,base,carbon=False):
    y,x=np.ogrid[:h*S,:w*S]
    light=10*(1-y/(h*S)) + 3*np.cos(x/(w*S)*3+y/(h*S)*4)
    if carbon:
        light+=1.8*np.cos((x+y)*.7)+1.2*np.sin((x-y)*.8)
    light+=rng.normal(0,1.4,(h*S,w*S))
    return Image.fromarray(np.uint8(np.clip(light[:,:,None]+np.array(base),0,255))).convert('RGBA')
def panel(img,box,r,base,carbon=False):
    x,y,w,h=box
    tile=metal(w,h,base,carbon)
    mask=Image.new('L',tile.size)
    ImageDraw.Draw(mask).rounded_rectangle((0,0,w*S-1,h*S-1),r*S,fill=255)
    img.paste(tile,(x*S,y*S),mask)
    if w >= 400:
        layer=tile.copy()
        layer.putalpha(mask)
        parts=ROOT/'design'/'layers'
        parts.mkdir(exist_ok=True)
        layer.save(parts/f'panel-{x}-{y}.png')
    d=ImageDraw.Draw(img)
    for k,color in enumerate(['#050607','#414b4d','#15191a']):
        d.rounded_rectangle((x*S+k,y*S+k,(x+w)*S-1-k,(y+h)*S-1-k),r*S,outline=color,width=1)
def knob(name,size):
    n=size*S
    y,x=np.mgrid[:n,:n]
    x=(x+.5-n/2)/(n/2); y=(y+.5-n/2)/(n/2)
    a=np.arctan2(y,x); r=np.hypot(x,y)
    light=13+29*np.maximum(0,np.cos(2*(a+1.29)))**6+8*(1-r)
    light+=rng.normal(0,1.2,r.shape)+1.7*np.sin(r*n*2.9)
    bevel=78+72*np.cos(a+1.8)+9*np.cos(r*n)
    light=np.where(r>.89,bevel,light)
    light=np.where(r>.925,13+6*np.cos(a),light)
    light=np.where(r>.956,46+39*np.cos(a+1.8),light)
    light=np.where(r>.977,8,light)
    rgba=np.stack([light,light+3,light+5,np.clip((1-r)*n,0,1)*255],axis=-1)
    Image.fromarray(np.uint8(np.clip(rgba,0,255))).save(OUT/(name+'.png'))
knob('gravitycap',396);knob('smallcap',110)
im=metal(1584,990,(10,14,16),True)
panel(im,(4,4,1576,982),24,(9,13,14),True)
for box,r,base in [((13,21,1558,99),13,(3,6,7)),((14,143,491,754),27,(12,16,17)),((519,140,517,756),26,(0,1,1)),((1051,147,520,246),26,(15,19,20)),((1051,405,520,226),26,(14,17,18)),((1051,642,520,250),26,(14,18,19))]:
    panel(im,box,r,base)
d=ImageDraw.Draw(im)
def line(coords,color,width=1):
    d.line(tuple(int(v*S) for v in coords),fill=color,width=width*S)
for x,y1,y2 in [(451,49,89),(919,49,89),(1310,179,357),(1230,433,603),(1408,433,603),(1310,679,853)]:
    line((x,y1,x,y2),'#525858')
for x1,x2 in [(100,187),(364,446)]:
    line((x1,799,x2,799),'#435350')
for y in [4,963]:
    for x in range(50,1530):
        intensity=int(15+48*math.sin(math.pi*(x-50)/1480)**8)
        d.point((x*S,y*S),fill=(intensity,intensity+13,intensity+12))
for mx,my in [(24,23),(1558,23),(24,961),(1558,961)]:
    for r,c in [(12,'#050708'),(10,'#50575a'),(8,'#252b2d')]:
        d.ellipse(((mx-r)*S,(my-r)*S,(mx+r)*S,(my+r)*S),fill=c)
    for a in [.7,2.27]:
        dx,dy=5*math.cos(a),5*math.sin(a)
        line((mx-dx,my-dy,mx+dx,my+dy),'#080a0b',2)
im.save(OUT/'housing.png')
def font(n):
    for f in ['C:/Windows/Fonts/segoeuil.ttf','/System/Library/Fonts/Supplemental/Arial.ttf','DejaVuSans.ttf']:
        try:return ImageFont.truetype(f,n*S)
        except OSError:pass
    raise RuntimeError('Install a TrueType font')
def title(name,words,n,spacing):
    f=font(n);adv=[f.getlength(c)+spacing*S for c in words]
    img=Image.new('RGBA',(math.ceil(sum(adv)),math.ceil(n*1.6*S)))
    draw=ImageDraw.Draw(img);x=0
    for c,a in zip(words,adv):
        draw.text((int(x),0),c,font=f,fill='#dde4e3',stroke_width=0);x+=a
    img.crop(img.getbbox()).save(OUT/(name+'.png'))
title('brand','D.A PRODUCTION',34,3)
title('wordmark','BLACK HOLE',34,10)
for label in ['GRAVITY','PULL','EVENT HORIZON','MASS','TIME','FREEZE','MOTION','MIX']:
    title('legend'+label.lower().replace(' ',''),label,37 if label=='GRAVITY' else 22,4 if label=='GRAVITY' else 2)
for name,w,h in [('nav',320,50),('savekey',78,50),('bypasskey',118,50),('freezekey',120,55)]:
    for active in ([False,True] if 'key' in name and name!='savekey' else [False]):
        im=Image.new('RGBA',(w*S,h*S));panel(im,(4,4,w-8,h-8),12,(7,13,15))
        if active:
            glow=Image.new('RGBA',im.size);g=ImageDraw.Draw(glow)
            g.rounded_rectangle((5*S,5*S,(w-5)*S,(h-5)*S),12*S,outline='#8ef7ed',width=2*S)
            im=Image.alpha_composite(im,glow.filter(ImageFilter.GaussianBlur(2*S)));im=Image.alpha_composite(im,glow)
        im.save(OUT/(name+('on' if active else '')+'.png'))

