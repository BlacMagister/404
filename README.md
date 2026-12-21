# Bunga buat kamu

[Tonton di GitHub Pages](https://blacmagister.github.io/404/)

Film 82 detik, 24 fps. Renderer C++ di love/film.cpp merender langsung pada 3840 × 2160. Pilihan 1080p dibuat dari master 4K. Musik dan efek stereo disintesis oleh love/music.py.

Gunakan g++, Python 3, Pillow dengan FreeType, NumPy dan FFmpeg. Jalankan dari root repo.

```bash
for n in {0..7}; do bash render.sh render "$n"; done
bash render.sh publish
```

## Aset

- Foto [Venice Sunset](https://polyhaven.com/a/venice_sunset) dan tekstur [Wood Table 001](https://polyhaven.com/a/wood_table_001) dari Poly Haven, CC0.
- Fredoka dari Google Fonts, SIL Open Font License di love/OFL.txt.

Proyek sebelumnya tersimpan di race/ dan archive/.
