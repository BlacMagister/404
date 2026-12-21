from PIL import Image, ImageFilter, ImageFont,ImageDraw
import struct,sys
from pathlib import Path
out=Path(sys.argv[1])
# A long-lens crop of the lagoon, filtered separately from the foreground.
sky=Image.open('love/venice.jpg').crop((2630,970,6270,2550)).resize((4800,2080),Image.Resampling.LANCZOS)
sky=sky.filter(ImageFilter.GaussianBlur(4.8))
(out/'lagoon').write_bytes(sky.tobytes())
wood=Image.open('love/table.jpg').transpose(Image.Transpose.ROTATE_90)
(out/'wood').write_bytes(wood.tobytes())
titles=[
('Jangan Kedip!',142),('satu foto berdua. masa susah?',47),
('3',88),('2',88),('1',88),('01    /    Aku kedip.',51),
('02    /    Gantian kamu.',51),('03    /    Kok aku yang pakai pita?',49),
('04    /    Akhirnya kompak.',52),('Kalau fotonya sama kamu,',69),
('yang gagal pun nggak mau kuhapus.',65),('Aku sayang kamu.',82),
('Lagi?',58),('Sekali lagi.',57),('Kali ini, tahan...',52),
('01',32),('02',32),('03',32),('04',32),('AUTO',27)]
with (out/'titles').open('wb') as fp:
    for s,size in titles:
        font=ImageFont.truetype('love/Fredoka.ttf',size*2)
        font.set_variation_by_axes([570,100])
        l,t,r,b=font.getbbox(s)
        img=Image.new('L',(r-l+8,b-t+8))
        ImageDraw.Draw(img).text((4-l,4-t),s,font=font,fill=255)
        fp.write(struct.pack('ii',*img.size)+img.tobytes())
