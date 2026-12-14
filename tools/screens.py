from PIL import Image,ImageDraw,ImageFont
import numpy as np, math
green='#37ed92';white='#f6faf8';gray='#acb8b7';bg='#0e1416'
songs=['Aurora','Alta marea','Orbita']
def text(x,y,t,size,c=white,b=True,anchor='lm'):
 d.text((x,y),t,font=ImageFont.truetype('arialbd.ttf' if b else 'arial.ttf',size),fill=c,anchor=anchor)
def save():
 f.write(np.asarray(im)[::-1,:,::-1].transpose(1,0,2).tobytes())
def cover(x,y,w,i):
 a=Image.new('RGB',(150,150),['#15483c','#1d315d','#522039'][i]);z=ImageDraw.Draw(a)
 z.ellipse((41,18,109,86),fill=['#e6ffa5','#ffdc99','#ffb96a'][i])
 for j in range(24):
  yy=[67+j*4+16*math.cos(u/31+i+j*.12)+9*math.sin(u/17+i*3+j*.09) for u in range(150)]
  pts=list(enumerate(yy))
  z.polygon(pts+[(149,160),(0,160)],fill=bg)
  z.line(pts,fill=['#41efad','#72baff','#fa7796'][i],width=2)
 a=a.resize((w,w));mask=Image.new('L',a.size);ImageDraw.Draw(mask).rounded_rectangle((0,0,w-1,w-1),w//12,255);im.paste(a,(x,y),mask)
with open('packaging/screens.rgb','wb') as f:
 for i in range(3):
  im=Image.new('RGB',(400,240),bg);d=ImageDraw.Draw(im)
  for j,h in enumerate([4,8,6,3]):d.rounded_rectangle((18+j*4,20-h,20+j*4,20+h),1,green)
  text(41,20,'NewSpotify 3DS',15);text(382,20,'DEMO   /   1.3.0',11,gray,anchor='rm')
  cover(18,47,146,i)
  text(183,67,'SINTESI LOCALE',11,green);text(182,98,songs[i],30);text(183,125,['Ambient','Synth pop','Elettronica'][i],16,gray,False)
  text(183,174,'0'+str(i+1)+'   /   03',13)
  text(18,220,'0:00',12,gray);text(382,220,'0:16',12,gray,anchor='rm')
  save()
  bot=Image.new('RGB',(320,240),bg);d=ImageDraw.Draw(bot)
  text(15,15,'Brani demo',16);text(305,15,'START   Esci',11,gray,anchor='rm')
  im=bot
  for k,s in enumerate(songs):
   y=31+42*k
   d.rounded_rectangle((10,y,310,y+39),8,'#19392f' if i==k else '#192124')
   cover(16,y+4,32,k);text(60,y+20,s,15,green if i==k else white);text(295,y+20,'0:16',12,gray,False,'rm')
  for sign in (-1,1):
   x=160+sign*69
   d.polygon([(x+sign*7,191),(x-sign*7,182),(x-sign*7,200)],white)
   d.rectangle((x+sign*10-1,182,x+sign*10+1,200),white)
  d.ellipse((134,165,186,217),green)
  text(160,229,'L / R   Cambia brano      A   Play / Pausa',12,gray,anchor='mm')
  save()

 # Final 400x240 frame follows the three top/bottom pairs.
 im=Image.new('RGB',(1600,960),'black')
 d=ImageDraw.Draw(im)
 d.ellipse((576,256,1023,703),fill='#1ed760')
 for x0,y0,x1,y1,cx,cy,r in [(123,159,288,174,211,133,11),(133,196,275,210,207,174,9),(142,231,263,244,207,214,7)]:
  for t in np.linspace(0,1,240):
   x=596+(1-t)**2*x0+2*t*(1-t)*cx+t*t*x1
   y=280+(1-t)**2*y0+2*t*(1-t)*cy+t*t*y1
   x,y=800+1.63*(x-800),480+1.63*(y-480)
   d.ellipse((x-r*1.48,y-r*1.48,x+r*1.48,y+r*1.48),'black')
 im=im.resize((400,240),Image.Resampling.LANCZOS)
 im.save('docs/Avvio.png')
 save()
# UI type atlas: printable ASCII at two sizes, with advances.
with open('packaging/font.bin','wb') as atlas:
 for size in (13,16):
  face=ImageFont.truetype('arialbd.ttf',size)
  for code in range(32,127):
   mask=Image.new('L',(20,22))
   ImageDraw.Draw(mask).text((0,0),chr(code),font=face,fill=255)
   atlas.write(bytes([round(face.getlength(chr(code)))]))
   atlas.write(mask.tobytes())
