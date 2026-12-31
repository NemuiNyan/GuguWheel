from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
p=Path(__file__).resolve().parent
im=Image.open(p/'res/original.png').convert('RGBA')
# Restore the pastel paper behind the old static text; retain the illustration.
def panel(box,a,b):
 x,y,r,t=box
 m=Image.new("L",im.size)
 ImageDraw.Draw(m).rounded_rectangle(box,48,255)
 m=m.filter(ImageFilter.GaussianBlur(19))
 grad=Image.linear_gradient('L').resize((r-x,t-y))
 back=Image.new('RGBA',im.size,a)
 back.paste(Image.composite(Image.new('RGB',grad.size,b),Image.new('RGB',grad.size,a),grad),(x,y))
 im.paste(back,(0,0),m.point(lambda n:min(255,n*2)))
panel((114,270,842,698),'#fffbfa','#f0f7ff')
panel((115,711,1425,886),'#fffaf6','#eff8ff')
font=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',140)
for i,ch in enumerate('咕咕轮盘'):
 tile=Image.new('RGBA',(198,216));d=ImageDraw.Draw(tile)
 for dy,col,sw in [(13,'#ffc6d2',4),(0,'#fffefd',8),(0,'#506588',2)]:
  d.text((99,102+dy),ch,font=font,anchor='mm',fill=col,stroke_width=sw,stroke_fill=col)
 im.alpha_composite(tile.rotate([4,-3,2,-3][i],resample=Image.Resampling.BICUBIC),(124+153*i,279))
im.save(p/'res/home.png')
icon=Image.new('RGBA',(512,512))
d=ImageDraw.Draw(icon)
d.rounded_rectangle((14,14,498,498),132,'#89bff9','#627ea9',10)
d.rounded_rectangle((26,26,486,486),121,'#f7fbff')
for i in range(8):
 d.pieslice((44,44,468,468),i*45+3,i*45+42,['#83b9fd','#ffcedd','#ffe1a5','#addce9'][i%4])
d.ellipse((96,96,416,416),'#fff8f4')
bird=im.crop((991,303,1283,569)).resize((304,278))
mask=Image.new('L',bird.size);ImageDraw.Draw(mask).ellipse((5,1,299,277),255)
icon.paste(bird,(104,117),mask)
icon.save(p/'wheel.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
icon.resize((128,128),Image.Resampling.LANCZOS).save(p/'icon.png')
