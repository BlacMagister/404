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
('Bunga buat kamu',133),('sebuah misi romantis',43),
('Hari ini harus romantis.',52),('Tenang. Sudah latihan.',50),
('Cuma perlu kasih bunga.',50),('Haa...',62),('HAAAA...',82),
('Aman.',56),('HACIIIM!',103),('Bunganya...',54),('Lho?',63),
('Ternyata,',53),('aku yang jadi bunganya.',67),
('Buat kamu,',88),('yang selalu bikin aku senyum.',49),
('Aku sayang kamu.',88),('Setiap hari. Termasuk hari ini.',46),
('Haa...',48),('Jangan lagi...',54),('Eh, kita kembaran!',58)]
with (out/'titles').open('wb') as fp:
    for s,size in titles:
        font=ImageFont.truetype('love/Fredoka.ttf',size*2)
        font.set_variation_by_axes([570,100])
        l,t,r,b=font.getbbox(s)
        img=Image.new('L',(r-l+8,b-t+8))
        ImageDraw.Draw(img).text((4-l,4-t),s,font=font,fill=255)
        fp.write(struct.pack('ii',*img.size)+img.tobytes())
