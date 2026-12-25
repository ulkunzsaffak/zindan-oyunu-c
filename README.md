# Yosunlu Harabe Zindan

C ve raylib ile yazılmış, hamle tabanlı zindan ve hazine avı oyunu. Tuzaklardan kaçıp anahtarı bulur, hamlelerin bitmeden kapıya ulaşmaya çalışırsın.

![Oynanış](oynanis.gif)

## Özellikler
- Metin dosyalarından okunan iki bölüm (`bolum1.txt`, `bolum2.txt`)
- Bölüm başına 40 hamle, toplam 3 can
- Kabarcık Sıralama (Bubble Sort) ile altına veya ağırlığa göre dizilen envanter
- Bölüm sonuçlarını dosyaya kaydeden ve ekranda gösteren rapor sistemi
- Harita dosyası eksik veya bozuksa çökmeden hata mesajı gösterme

## Kullanılan teknolojiler
C (C99), raylib 5.x

## Nasıl çalıştırılır
Windows'ta raylib `C:\raylib` klasöründe kuruluyken:

```
gcc main.c -o zindan.exe -std=c99 -Wall -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
zindan.exe
```

`bolum1.txt`, `bolum2.txt` ve `assets` klasörü `zindan.exe` ile aynı yerde olmalıdır.

## Kontroller
| Tuş | İşlev |
|---|---|
| Enter | Başla |
| W A S D / yön tuşları | Hareket |
| I | Envanter |
| Tab | Sıralama kriterini değiştir (envanter açıkken) |
| 1 / 2 | Bölüm seç |
| R | Oyun bitince yeniden oyna |
| B | Oyun bitince başlık ekranına dön |

## Ekip
Algoritmalar ve Programlama dersi dönem projesi.

- **Gizem Zeybek:** Harita, dosya okuma ve kayıt sistemi
- **Selin Ordukaya:** Hareket, hazine envanteri ve Bubble Sort
- **Ülkü Naz Şaffak:** Oyun döngüsü, durum yönetimi, başlık, HUD ve bitiş ekranları

Kod yapay zekâ desteğiyle geliştirildi, görseller Google Gemini ile üretildi.
