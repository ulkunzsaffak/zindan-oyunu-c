// ======================================================================
//  YOSUNLU HARABE ZINDAN - Zindan Macerasi ve Hazine Avi (Alternatif 1)
//  Algoritmalar ve Programlama - Donem Projesi (C + raylib 5.x)
//
//  Moduller:
//   1. Kisi (Gizem ZEYBEK)    : Dosya islemleri (HaritaYukle, RaporKaydet, GecmisSkorlariOku)
//   2. Kisi (Selin ORDUKAYA)  : Hazine katalogu, hareket + envanter, Bubble Sort, skor
//   3. Kisi (Ulku Naz SAFFAK) : Durum ekranlari, HUD, filigran, ana dongu
// ======================================================================
#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define SATIR 10
#define SUTUN 15
#define KARE_BOYUT 64

#define BASLANGIC_HAMLE   40   // Her bolum basinda verilen hamle
#define BASLANGIC_CAN      3
#define TOPLAM_BOLUM       2   // bolum1.txt, bolum2.txt
#define TUZAK_HASARI       1   // 2 kodlu karea basinca giden can
#define KATALOG_BOYUTU     5
#define ENVANTER_KAPASITE 15

#define RAPOR_DOSYASI     "maceraci_rapor.txt"
#define RAPOR_SATIR       12
#define RAPOR_SATIR_UZUNLUK 100

#define SIRA_ALTIN    0   // Altin degerine gore buyukten kucuge
#define SIRA_AGIRLIK  1   // Agirliga gore kucukten buyuge

typedef struct {
    int id;
    char isim[20];
    int agirlik;
    int altinDegeri;
    bool toplandiMi;
} Hazine;

typedef struct {
    int satir;
    int sutun;
    int kalanHamle;
    int can;
    int anahtarSayisi;
    Hazine envanter[15];
    int envanterSayaci;
} Maceraci;

typedef enum {
    DURUM_BASLIK = 0,
    DURUM_OYNANIYOR = 1,
    DURUM_OYUN_BITTI = 2
} OyunDurumu;

// ==========================================
// 2. KISI MODULU: HAZINE KATALOGU
// Haritadaki her hazine (3) sandigi, bu sabit katalogdan SIRAYLA
// (envanterSayaci % 5) secilerek envantere eklenir.
// Degerler ve agirliklar bilerek farkli: iki siralama kriteri farkli sonuc verir.
// ==========================================
const Hazine katalog[KATALOG_BOYUTU] = {
    { 1, "Altin Kadeh", 5, 150, false },
    { 2, "Yakut Yuzuk", 2, 300, false },
    { 3, "Gumus Kolye", 3, 120, false },
    { 4, "Zumrut Tac",  8, 500, false },
    { 5, "Antik Vazo",  6,  80, false }
};

// ==========================================
// 2. KISI MODULU: HAREKET, CARPISMA, ENVANTER
// ==========================================

// Sifirdan oyun icin oyuncunun tum degerlerini ilk haline getirir.
// (Isaretci ile gelen struct dogrudan guncellenir.)
void OyuncuyuSifirla(Maceraci *oyuncu) {
    memset(oyuncu, 0, sizeof(Maceraci));
    oyuncu->kalanHamle = BASLANGIC_HAMLE;
    oyuncu->can = BASLANGIC_CAN;
}

// ZORUNLU ISARETCI FONKSIYONU (foyde istenen imza birebir).
// Karakteri (hedefSatir, hedefSutun) karesine tasimaya calisir:
//  - Harita disi / duvar (1): hareket olmaz, hamle harcanmaz.
//  - Kilitli kapi (9): anahtar yoksa hareket olmaz, hamle harcanmaz.
//  - Gecerli her hareket 1 hamle harcar.
//  - Tuzak (2): can azalir.
//  - Hazine (3): katalogdan secilip envantere eklenir, kare bosalir.
//  - Anahtar (4): anahtarSayisi artar, kare bosalir.
void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR][SUTUN], int hedefSatir, int hedefSutun) {
    if (hedefSatir < 0 || hedefSatir >= SATIR || hedefSutun < 0 || hedefSutun >= SUTUN) return;

    int hucre = harita[hedefSatir][hedefSutun];

    if (hucre == 1) return;                                // duvar
    if (hucre == 9 && oyuncu->anahtarSayisi <= 0) return;  // kilitli kapi

    oyuncu->satir = hedefSatir;
    oyuncu->sutun = hedefSutun;
    oyuncu->kalanHamle--;

    if (hucre == 2) {
        oyuncu->can -= TUZAK_HASARI;
    } else if (hucre == 3) {
        if (oyuncu->envanterSayaci < ENVANTER_KAPASITE) {
            Hazine yeni = katalog[oyuncu->envanterSayaci % KATALOG_BOYUTU];
            yeni.toplandiMi = true;
            oyuncu->envanter[oyuncu->envanterSayaci] = yeni;
            oyuncu->envanterSayaci++;
            harita[hedefSatir][hedefSutun] = 0;
        }
    } else if (hucre == 4) {
        oyuncu->anahtarSayisi++;
        harita[hedefSatir][hedefSutun] = 0;
    }
}

// Siralama kriterine gore "a, b'den sonra gelmeli mi?" (yani yer degistirmeli mi?)
bool YerDegistirmeliMi(const Hazine *a, const Hazine *b, int kriter) {
    if (kriter == SIRA_ALTIN) return a->altinDegeri < b->altinDegeri;  // buyukten kucuge
    return a->agirlik > b->agirlik;                                    // kucukten buyuge
}

// KABARCIK SIRALAMA (BUBBLE SORT)
// Komsu elemanlari karsilastirir, yanlis sirada olanlari takas eder.
// Her turda en "kucuk" eleman sona kabarcik gibi cikar. Takas olmazsa erken biter.
// Donus degeri: takas sayisi. karsilastirma: isaretciyle karsilastirma sayisini dondurur.
int KabarcikSirala(Hazine dizi[], int n, int kriter, int *karsilastirma) {
    int takas = 0;
    *karsilastirma = 0;
    for (int i = 0; i < n - 1; i++) {
        bool takasOldu = false;
        for (int j = 0; j < n - 1 - i; j++) {
            (*karsilastirma)++;
            if (YerDegistirmeliMi(&dizi[j], &dizi[j + 1], kriter)) {
                Hazine gecici = dizi[j];
                dizi[j] = dizi[j + 1];
                dizi[j + 1] = gecici;
                takas++;
                takasOldu = true;
            }
        }
        if (!takasOldu) break;
    }
    return takas;
}

// Envanterin KOPYASINI siralar (orijinal toplanma sirasi bozulmaz, boylece
// panelde "sirlamadan once / sonra" yan yana gosterilebilir).
int EnvanteriSirala(const Maceraci *oyuncu, Hazine sirali[], int kriter, int *karsilastirma) {
    for (int i = 0; i < oyuncu->envanterSayaci; i++) sirali[i] = oyuncu->envanter[i];
    return KabarcikSirala(sirali, oyuncu->envanterSayaci, kriter, karsilastirma);
}

// Toplam skor = toplanan altin degeri + kalan hamle * 10
int SkorHesapla(const Maceraci *oyuncu) {
    int toplamAltin = 0;
    for (int i = 0; i < oyuncu->envanterSayaci; i++) toplamAltin += oyuncu->envanter[i].altinDegeri;
    return toplamAltin + oyuncu->kalanHamle * 10;
}

// ==========================================
// 3. KISI MODULU: DURUM YONETIMI
// ==========================================

// Isaretci fonksiyonu: Oyun bitis durumunu gunceller.
// Kapiya ulasma kontrolu once yapilir: son hamlede kapiya varan oyuncu kazanir.
void OyunDurumunuGuncelle(const Maceraci *oyuncu, OyunDurumu *mevcutDurum, bool *kazandiMi, bool kapiyaUlastiMi) {
    if (*mevcutDurum != DURUM_OYNANIYOR) return;

    if (kapiyaUlastiMi) {
        *kazandiMi = true;
        *mevcutDurum = DURUM_OYUN_BITTI;
    } else if (oyuncu->can <= 0 || oyuncu->kalanHamle <= 0) {
        *kazandiMi = false;
        *mevcutDurum = DURUM_OYUN_BITTI;
    }
}

// ==========================================
// 1. KISI MODULU: DOSYA ISLEMLERI (FILE I/O)
// ==========================================

// Haritayi once gecici matrise okur; dosya eksik/hatali ise mevcut harita bozulmaz.
// Basarili ise 5 (baslangic) kodunu bulup oyuncunun konumunu ayarlar ve kareyi bosaltir.
bool HaritaYukle(const char *dosyaAdi, int harita[SATIR][SUTUN], Maceraci *oyuncu) {
    int gecici[SATIR][SUTUN];
    int baslangicSatir = -1, baslangicSutun = -1;

    FILE *dosya = fopen(dosyaAdi, "r");
    if (dosya == NULL) return false;

    for (int i = 0; i < SATIR; i++) {
        for (int j = 0; j < SUTUN; j++) {
            int deger;
            if (fscanf(dosya, "%d", &deger) != 1) {   // eksik satir/sutun veya bozuk karakter
                fclose(dosya);
                return false;
            }
            if (deger < 0 || deger > 9) deger = 0;    // gecersiz kod -> bos kare
            if (deger == 5) {
                if (baslangicSatir == -1) {
                    baslangicSatir = i;
                    baslangicSutun = j;
                }
                deger = 0;
            }
            gecici[i][j] = deger;
        }
    }
    fclose(dosya);

    if (baslangicSatir == -1) return false;           // baslangic konumu (5) yok

    for (int i = 0; i < SATIR; i++)
        for (int j = 0; j < SUTUN; j++)
            harita[i][j] = gecici[i][j];

    oyuncu->satir = baslangicSatir;
    oyuncu->sutun = baslangicSutun;
    return true;
}

// Bolumu yukler; hata olursa hata mesajini doldurur.
bool BolumuYukle(int bolum, int harita[SATIR][SUTUN], Maceraci *oyuncu, char hata[100]) {
    char dosyaAdi[40];
    snprintf(dosyaAdi, sizeof(dosyaAdi), "bolum%d.txt", bolum);
    bool tamam = HaritaYukle(dosyaAdi, harita, oyuncu);
    if (!tamam) snprintf(hata, 100, "HATA: %s eksik veya hatali!", dosyaAdi);
    return tamam;
}

// Raporu dosyanin SONUNA ekler (onceki oturumlarin kayitlari korunur).
// Hazineler Altin Degerine gore (Bubble Sort ile) buyukten kucuge yazilir.
void RaporKaydet(const char *dosyaAdi, int bolumNo, Maceraci oyuncu) {
    FILE *dosya = fopen(dosyaAdi, "a");
    if (dosya == NULL) return;

    Hazine sirali[ENVANTER_KAPASITE];
    int karsilastirma;
    int takas = EnvanteriSirala(&oyuncu, sirali, SIRA_ALTIN, &karsilastirma);
    (void)takas;

    fprintf(dosya, "Bolum %d | Skor: %d | Hamle: %d | Hazine: %d\n",
            bolumNo, SkorHesapla(&oyuncu), oyuncu.kalanHamle, oyuncu.envanterSayaci);

    for (int i = 0; i < oyuncu.envanterSayaci; i++) {
        fprintf(dosya, " - %s (Altin: %d, Agirlik: %d)\n",
                sirali[i].isim, sirali[i].altinDegeri, sirali[i].agirlik);
    }
    fprintf(dosya, "----------------------------------\n");
    fclose(dosya);
}

// Dosyadaki SON kayitlari okur (en yeniler gorunsun diye bastaki satirlar atlanir).
// Ayirac cizgileri (---) listeye alinmaz.
int GecmisSkorlariOku(const char *dosyaAdi, char satirlar[RAPOR_SATIR][RAPOR_SATIR_UZUNLUK]) {
    FILE *dosya = fopen(dosyaAdi, "r");
    if (dosya == NULL) return 0;

    char tampon[RAPOR_SATIR_UZUNLUK];
    int gecerliToplam = 0;
    while (fgets(tampon, RAPOR_SATIR_UZUNLUK, dosya) != NULL) {
        if (strncmp(tampon, "---", 3) != 0) gecerliToplam++;
    }
    rewind(dosya);

    int atlanacak = (gecerliToplam > RAPOR_SATIR) ? gecerliToplam - RAPOR_SATIR : 0;
    int sira = 0, okunan = 0;
    while (okunan < RAPOR_SATIR && fgets(tampon, RAPOR_SATIR_UZUNLUK, dosya) != NULL) {
        if (strncmp(tampon, "---", 3) == 0) continue;
        if (sira++ < atlanacak) continue;
        // Liste yarim bir kaydin ortasindan baslamasin: ilk satir "Bolum" olmali
        if (okunan == 0 && strncmp(tampon, "Bolum", 5) != 0) continue;

        tampon[strcspn(tampon, "\r\n")] = '\0';
        strcpy(satirlar[okunan], tampon);
        okunan++;
    }
    fclose(dosya);
    return okunan;
}

// Okunan satirlar icinden en son "Bolum ..." baslik satirini bulur (yoksa NULL).
const char *SonKayitBasligi(char satirlar[RAPOR_SATIR][RAPOR_SATIR_UZUNLUK], int satirSayisi) {
    for (int i = satirSayisi - 1; i >= 0; i--) {
        if (strncmp(satirlar[i], "Bolum", 5) == 0) return satirlar[i];
    }
    return NULL;
}

// ==========================================
// GORSEL YARDIMCILAR
// ==========================================
Texture2D SeffafDokuYukle(const char *yol) {
    Image img = LoadImage(yol);
    if (img.data != NULL) {
        Color beyaz1 = { 255, 255, 255, 255 };
        Color beyaz2 = { 254, 254, 254, 255 };
        Color beyaz3 = { 253, 253, 253, 255 };
        Color seffaf = { 0, 0, 0, 0 };
        ImageColorReplace(&img, beyaz1, seffaf);
        ImageColorReplace(&img, beyaz2, seffaf);
        ImageColorReplace(&img, beyaz3, seffaf);
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

void KareCiz(Texture2D tex, int x, int y, int boyut, Color ton) {
    Rectangle kaynak = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    Rectangle hedef  = { (float)x, (float)y, (float)boyut, (float)boyut };
    Vector2 orijin   = { 0.0f, 0.0f };
    DrawTexturePro(tex, kaynak, hedef, orijin, 0.0f, ton);
}

// ==========================================
// 3. KISI MODULU: EKRANLAR VE HUD
// ==========================================
void BaslikEkraniCiz(Texture2D texOyuncu, Texture2D texSandik, Texture2D texAnahtar, const char *sonKayit) {
    Color parsomonZemin = { 232, 216, 182, 255 };
    Color parsomonRulo  = { 196, 172, 128, 255 };
    Color parsomonKenar = { 130, 100, 60, 255 };
    Color koyuKahve     = { 58, 38, 18, 255 };
    Color ortaKahve     = { 95, 65, 35, 255 };
    Color altinVurgu    = { 165, 115, 20, 255 };

    DrawRectangle(310, 85, 860, 20, parsomonRulo);
    DrawRectangle(325, 105, 830, 560, parsomonZemin);
    DrawRectangleLines(325, 105, 830, 560, parsomonKenar);
    DrawRectangle(310, 665, 860, 20, parsomonRulo);

    DrawText("YOSUNLU HARABE ZINDAN", 445, 135, 38, koyuKahve);
    DrawText("Zindan Macerasi ve Hazine Avi", 555, 182, 21, altinVurgu);
    DrawLine(370, 220, 1110, 220, parsomonKenar);

    if (texOyuncu.id > 0) DrawTexturePro(texOyuncu, (Rectangle){0,0,(float)texOyuncu.width,(float)texOyuncu.height}, (Rectangle){390,245,56,56}, (Vector2){0,0}, 0, WHITE);
    DrawText("AMAC: Tuzaklardan kacin, hazineleri topla ve anahtari alip cikis kapisina ulas.", 465, 265, 17, koyuKahve);

    if (texSandik.id > 0) DrawTexturePro(texSandik, (Rectangle){0,0,(float)texSandik.width,(float)texSandik.height}, (Rectangle){390,320,56,56}, (Vector2){0,0}, 0, WHITE);
    DrawText("HAZINE & ENVANTER: [I] tusu ile hazineleri degerine veya agirligina gore sirala.", 465, 340, 17, koyuKahve);

    if (texAnahtar.id > 0) DrawTexturePro(texAnahtar, (Rectangle){0,0,(float)texAnahtar.width,(float)texAnahtar.height}, (Rectangle){390,395,56,56}, (Vector2){0,0}, 0, WHITE);
    DrawText("HAMLE TABANLI: Her adim 1 hamle harcar. Anahtar olmadan cikis kapisi acilmaz!", 465, 415, 17, koyuKahve);

    DrawLine(370, 475, 1110, 475, parsomonKenar);
    DrawText("KONTROLLER:  [W A S D / Yon Tuslari] Hareket   |   [I] Envanter   |   [1 / 2] Bolum Sec", 385, 500, 16, ortaKahve);

    DrawRectangle(475, 555, 530, 56, koyuKahve);
    DrawRectangleLines(475, 555, 530, 56, altinVurgu);
    DrawText("BASLAMAK ICIN [ENTER] TUSUNA BASIN", 515, 573, 21, parsomonZemin);

    // Kalicilik gosterimi: onceki oturumdan dosyadan okunan son kayit
    if (sonKayit != NULL) DrawText(TextFormat("Son kayit: %s", sonKayit), 385, 630, 16, ortaKahve);
    else DrawText("Son kayit: henuz kayit yok", 385, 630, 16, ortaKahve);
}

void OyunHUDCiz(Maceraci oyuncu, int aktifBolum, Texture2D texAnahtar) {
    Color panelArka    = { 28, 36, 28, 255 };
    Color panelCerceve = { 110, 135, 100, 255 };
    Color baslikYesil  = { 195, 225, 170, 255 };
    Color altinRenk    = { 245, 200, 75, 255 };

    DrawRectangle(25, 10, 1425, 42, panelArka);
    DrawRectangleLines(25, 10, 1425, 42, panelCerceve);

    DrawText(TextFormat("YOSUNLU HARABE ZINDAN  |  BOLUM %d", aktifBolum), 40, 21, 20, baslikYesil);

    // Can Gostergesi
    DrawText("CAN:", 475, 21, 19, WHITE);
    for (int i = 0; i < BASLANGIC_CAN; i++) {
        Color kutuRenk = (i < oyuncu.can) ? RED : DARKGRAY;
        DrawRectangle(530 + i * 28, 19, 22, 22, kutuRenk);
        DrawRectangleLines(530 + i * 28, 19, 22, 22, LIGHTGRAY);
    }

    // Kalan Hamle Doluluk Cubugu
    DrawText(TextFormat("HAMLE: %d/%d", oyuncu.kalanHamle, BASLANGIC_HAMLE), 650, 21, 19, WHITE);
    int barGenislik = 160;
    int doluGenislik = (oyuncu.kalanHamle * barGenislik) / BASLANGIC_HAMLE;
    if (doluGenislik < 0) doluGenislik = 0;
    Color barRenk = (oyuncu.kalanHamle > 10) ? GREEN : ORANGE;
    DrawRectangle(795, 20, barGenislik, 20, BLACK);
    DrawRectangle(795, 20, doluGenislik, 20, barRenk);
    DrawRectangleLines(795, 20, barGenislik, 20, panelCerceve);

    // Anahtar Rozeti
    if (texAnahtar.id > 0) DrawTexturePro(texAnahtar, (Rectangle){0,0,(float)texAnahtar.width,(float)texAnahtar.height}, (Rectangle){985,14,32,32}, (Vector2){0,0}, 0, WHITE);
    if (oyuncu.anahtarSayisi > 0) DrawText("ANAHTAR: VAR", 1022, 21, 19, altinRenk);
    else DrawText("ANAHTAR: YOK", 1022, 21, 19, GRAY);

    DrawText(TextFormat("HAZINE: %d", oyuncu.envanterSayaci), 1225, 21, 19, baslikYesil);
}

void OyunBittiEkraniCiz(Maceraci oyuncu, bool kazandiMi, int aktifBolum) {
    Color parsomonZemin = { 232, 216, 182, 255 };
    Color parsomonRulo  = { 196, 172, 128, 255 };
    Color parsomonKenar = { 130, 100, 60, 255 };
    Color koyuKahve     = { 58, 38, 18, 255 };
    Color durumRenk     = kazandiMi ? DARKGREEN : MAROON;

    DrawRectangle(360, 110, 760, 20, parsomonRulo);
    DrawRectangle(375, 130, 730, 500, parsomonZemin);
    DrawRectangleLines(375, 130, 730, 500, parsomonKenar);
    DrawRectangle(360, 630, 760, 20, parsomonRulo);

    if (kazandiMi) {
        DrawText("TEBRIKLER! ZINDANDAN KURTULDUN!", 445, 165, 30, durumRenk);
        DrawText(TextFormat("Tum bolumler tamamlandi (Bolum %d).", aktifBolum), 535, 210, 20, koyuKahve);
    } else {
        DrawText("MACERA SONA ERDI!", 545, 165, 32, durumRenk);
        DrawText("Canin veya kalan hamle hakkin tukendi.", 525, 210, 20, koyuKahve);
    }

    DrawLine(420, 255, 1060, 255, parsomonKenar);
    DrawText(TextFormat("Kalan Can         : %d", oyuncu.can), 500, 275, 24, koyuKahve);
    DrawText(TextFormat("Kalan Hamle       : %d", oyuncu.kalanHamle), 500, 315, 24, koyuKahve);
    DrawText(TextFormat("Toplanan Hazine   : %d adet", oyuncu.envanterSayaci), 500, 355, 24, koyuKahve);
    DrawText(TextFormat("Toplam Skor       : %d", SkorHesapla(&oyuncu)), 500, 395, 24, koyuKahve);
    DrawLine(420, 440, 1060, 440, parsomonKenar);

    DrawRectangle(490, 480, 500, 54, koyuKahve);
    DrawText("YENIDEN OYNAMAK ICIN [R] TUSUNA BASIN", 515, 497, 19, parsomonZemin);
    DrawText("Baslik ekranina donmek icin [B] tusuna basin.", 540, 555, 17, koyuKahve);
}

// ==========================================
// 2. KISI MODULU: ENVANTER / BUBBLE SORT PANELI
// Sol: toplanma sirasi (siralamadan once), Sag: Bubble Sort sonrasi.
// ==========================================
void HazineSatiriCiz(int x, int y, int no, const Hazine *h, Color renk, Color vurgu, int vurguKriter) {
    DrawText(TextFormat("%d.", no), x, y, 18, renk);
    DrawText(h->isim, x + 35, y, 18, renk);
    DrawText(TextFormat("%d", h->altinDegeri), x + 235, y, 18, (vurguKriter == SIRA_ALTIN) ? vurgu : renk);
    DrawText(TextFormat("%d", h->agirlik), x + 335, y, 18, (vurguKriter == SIRA_AGIRLIK) ? vurgu : renk);
}

void EnvanterPaneliCiz(const Maceraci *oyuncu, const Hazine sirali[], int kriter, int takas, int karsilastirma) {
    Color zemin   = { 232, 216, 182, 255 };
    Color kenar   = { 130, 100, 60, 255 };
    Color koyu    = { 58, 38, 18, 255 };
    Color orta    = { 95, 65, 35, 255 };
    Color vurgu   = { 190, 60, 20, 255 };
    Color altin   = { 165, 115, 20, 255 };

    int px = 45, py = 80, pw = 920, ph = 600;
    DrawRectangle(px, py, pw, ph, zemin);
    DrawRectangleLines(px, py, pw, ph, kenar);

    DrawText("ENVANTER - KABARCIK SIRALAMA (BUBBLE SORT)", px + 30, py + 16, 24, koyu);
    DrawText(kriter == SIRA_ALTIN ? "Kriter: ALTIN DEGERI (buyukten kucuge)"
                                  : "Kriter: AGIRLIK (kucukten buyuge)",
             px + 30, py + 50, 18, altin);

    int solX = px + 30, sagX = px + 480;
    DrawText("SIRALAMADAN ONCE (toplanma sirasi)", solX, py + 88, 18, orta);
    DrawText("SIRALAMADAN SONRA (Bubble Sort)", sagX, py + 88, 18, orta);

    DrawText("No  Isim", solX, py + 116, 16, orta);
    DrawText("Altin", solX + 235, py + 116, 16, orta);
    DrawText("Agirlik", solX + 335, py + 116, 16, orta);
    DrawText("No  Isim", sagX, py + 116, 16, orta);
    DrawText("Altin", sagX + 235, py + 116, 16, orta);
    DrawText("Agirlik", sagX + 335, py + 116, 16, orta);
    DrawLine(solX, py + 138, solX + 420, py + 138, kenar);
    DrawLine(sagX, py + 138, sagX + 420, py + 138, kenar);
    DrawLine(px + 465, py + 88, px + 465, py + 560, kenar);

    if (oyuncu->envanterSayaci == 0) {
        DrawText("Henuz hazine toplanmadi.", solX, py + 150, 18, orta);
        DrawText("Haritadaki sandiklara (hazine) git!", solX, py + 178, 18, orta);
    }
    for (int i = 0; i < oyuncu->envanterSayaci; i++) {
        int y = py + 146 + i * 27;
        HazineSatiriCiz(solX, y, i + 1, &oyuncu->envanter[i], koyu, koyu, -1);
        HazineSatiriCiz(sagX, y, i + 1, &sirali[i], koyu, vurgu, kriter);
    }

    DrawLine(px + 20, py + 565, px + pw - 20, py + 565, kenar);
    DrawText(TextFormat("Karsilastirma: %d   Takas: %d     |     [TAB] Kriteri degistir     [I] Kapat",
                        karsilastirma, takas), px + 30, py + 574, 17, koyu);
}

// ==========================================
// SAG PANEL: RAPOR PARSOMENI
// Ust kisim: su anki macera (canli). Alt kisim: maceraci_rapor.txt'den okunan gecmis kayitlar.
// ==========================================
void RaporPaneliCiz(const Maceraci *oyuncu, int aktifBolum,
                    char satirlar[RAPOR_SATIR][RAPOR_SATIR_UZUNLUK], int satirSayisi) {
    Color yazi   = { 62, 42, 22, 255 };
    Color cizgi  = { 150, 115, 70, 255 };
    Color soluk  = { 120, 90, 55, 255 };
    Color altin  = { 165, 115, 20, 255 };
    int x = 1030;

    // --- Su anki macera ---
    DrawText("SU ANKI MACERA", x, 136, 18, altin);
    DrawText(TextFormat("Bolum %d  |  Skor: %d  |  Hamle: %d",
                        aktifBolum, SkorHesapla(oyuncu), oyuncu->kalanHamle), x, 164, 16, yazi);
    DrawText(TextFormat("Can: %d  |  Anahtar: %s",
                        oyuncu->can, oyuncu->anahtarSayisi > 0 ? "VAR" : "YOK"), x, 188, 16, yazi);
    DrawText("Toplanan hazineler:", x, 214, 16, yazi);

    if (oyuncu->envanterSayaci == 0) {
        DrawText("Henuz yok - sandiklara git!", x + 10, 238, 16, soluk);
    } else {
        int gosterilecek = (oyuncu->envanterSayaci > 4) ? 4 : oyuncu->envanterSayaci;
        for (int i = 0; i < gosterilecek; i++) {
            const Hazine *h = &oyuncu->envanter[i];
            DrawText(TextFormat("- %s (%d altin, %d kg)", h->isim, h->altinDegeri, h->agirlik),
                     x + 10, 238 + i * 22, 16, yazi);
        }
        if (oyuncu->envanterSayaci > 4) {
            DrawText(TextFormat("... ve %d hazine daha ([I] ile gor)", oyuncu->envanterSayaci - 4),
                     x + 10, 238 + 4 * 22, 16, soluk);
        }
    }

    // --- Gecmis kayitlar (dosyadan) ---
    DrawLine(x, 354, 1420, 354, cizgi);
    DrawText("GECMIS KAYITLAR (maceraci_rapor.txt)", x, 364, 17, altin);

    if (satirSayisi == 0) {
        DrawText("Henuz kayit yok. Bolum bitince", x, 394, 16, soluk);
        DrawText("buraya otomatik eklenir.", x, 416, 16, soluk);
    } else {
        for (int i = 0; i < satirSayisi; i++) {
            DrawText(satirlar[i], x, 392 + i * 23, 15, yazi);
        }
    }
}

// ==========================================
// ANA PROGRAM
// ==========================================
int main(void) {
    const int ekranGenislik = 1480;
    const int ekranYukseklik = 790;

    InitWindow(ekranGenislik, ekranYukseklik, "Yosunlu Harabe Zindan - Piksel Sanat");
    SetTargetFPS(60);

    // Gorseller dongu BASLAMADAN bir kez yuklenir, kapanirken bosaltilir.
    Texture2D texZemin   = LoadTexture("assets/zemin.png");
    Texture2D texDuvar   = LoadTexture("assets/duvar.png");
    Texture2D texSandik  = SeffafDokuYukle("assets/sandik.png");
    Texture2D texTuzak   = SeffafDokuYukle("assets/tuzak.png");
    Texture2D texAnahtar = SeffafDokuYukle("assets/anahtar.png");
    Texture2D texKapi    = SeffafDokuYukle("assets/kapi.png");
    Texture2D texOyuncu  = SeffafDokuYukle("assets/karakter.png");

    Color arkaPlanKoyu   = { 18, 22, 18, 255 };
    Color zeminTon       = { 145, 155, 145, 255 };
    Color lavDisKirmizi  = { 180, 35, 15, 255 };
    Color lavIcTuruncu   = { 245, 120, 20, 255 };
    Color lavParlakSari  = { 255, 210, 60, 255 };
    Color parsomonZemin  = { 232, 216, 182, 255 };
    Color parsomonRulo   = { 196, 172, 128, 255 };
    Color parsomonKenar  = { 130, 100, 60, 255 };
    Color parsomonYazi   = { 62, 42, 22, 255 };
    Color parsomonCizgi  = { 150, 115, 70, 255 };
    Color altBilgiYesil  = { 155, 195, 140, 255 };
    Color kayitYesil     = { 130, 230, 130, 255 };

    int harita[SATIR][SUTUN] = {{0}};
    int aktifBolum = 1;
    Maceraci oyuncu;
    OyuncuyuSifirla(&oyuncu);

    char hataMesaji[100] = "";
    bool haritaOkundu = BolumuYukle(aktifBolum, harita, &oyuncu, hataMesaji);

    // Onceki oturumlardan kalan kayitlar program acilirken dosyadan okunur (kalicilik)
    char kayitSatirlari[RAPOR_SATIR][RAPOR_SATIR_UZUNLUK];
    int okunanSatirSayisi = GecmisSkorlariOku(RAPOR_DOSYASI, kayitSatirlari);

    OyunDurumu mevcutDurum = DURUM_BASLIK;
    bool kazandiMi = false;
    bool kapiyaUlastiMi = false;

    // Envanter / siralama paneli durumu
    bool envanterAcik = false;
    int siralamaKriteri = SIRA_ALTIN;
    Hazine siraliEnvanter[ENVANTER_KAPASITE];
    int takasSayisi = 0, karsilastirmaSayisi = 0;

    // Ekranin altinda kisa sureli bildirim
    char bildirim[80] = "";
    float bildirimSure = 0.0f;

    while (!WindowShouldClose()) {
        if (bildirimSure > 0.0f) bildirimSure -= GetFrameTime();

        // ---------------- GUNCELLEME ----------------
        if (mevcutDurum == DURUM_BASLIK) {
            if (IsKeyPressed(KEY_ENTER)) {
                mevcutDurum = DURUM_OYNANIYOR;
            }
        } else if (mevcutDurum == DURUM_OYNANIYOR) {

            // [I]: envanter panelini ac/kapat (acilirken Bubble Sort calisir)
            if (IsKeyPressed(KEY_I)) {
                envanterAcik = !envanterAcik;
                if (envanterAcik) {
                    takasSayisi = EnvanteriSirala(&oyuncu, siraliEnvanter, siralamaKriteri, &karsilastirmaSayisi);
                }
            }

            if (envanterAcik) {
                // [TAB]: siralama kriterini degistir ve yeniden sirala
                if (IsKeyPressed(KEY_TAB)) {
                    siralamaKriteri = (siralamaKriteri == SIRA_ALTIN) ? SIRA_AGIRLIK : SIRA_ALTIN;
                    takasSayisi = EnvanteriSirala(&oyuncu, siraliEnvanter, siralamaKriteri, &karsilastirmaSayisi);
                }
            } else {
                // Bolum secme: secilen bolum sifirdan baslar
                int secilen = 0;
                if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) secilen = 1;
                if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) secilen = 2;
                if (secilen != 0) {
                    OyuncuyuSifirla(&oyuncu);
                    aktifBolum = secilen;
                    haritaOkundu = BolumuYukle(aktifBolum, harita, &oyuncu, hataMesaji);
                }

                // Hareket: kare kare, tus basina tek adim
                int hedefSatir = oyuncu.satir, hedefSutun = oyuncu.sutun;
                bool tusBasildi = false;
                if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))    { hedefSatir--; tusBasildi = true; }
                else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  { hedefSatir++; tusBasildi = true; }
                else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  { hedefSutun--; tusBasildi = true; }
                else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) { hedefSutun++; tusBasildi = true; }

                if (tusBasildi && haritaOkundu) {
                    int oncekiSatir = oyuncu.satir, oncekiSutun = oyuncu.sutun;
                    int oncekiCan = oyuncu.can, oncekiHazine = oyuncu.envanterSayaci;
                    int oncekiAnahtar = oyuncu.anahtarSayisi;
                    bool hedefGecerli = (hedefSatir >= 0 && hedefSatir < SATIR && hedefSutun >= 0 && hedefSutun < SUTUN);
                    int hedefHucre = hedefGecerli ? harita[hedefSatir][hedefSutun] : 1;

                    KarakteriHareketEttir(&oyuncu, harita, hedefSatir, hedefSutun);

                    bool hareketEtti = (oyuncu.satir != oncekiSatir || oyuncu.sutun != oncekiSutun);
                    if (hedefHucre == 9 && !hareketEtti) {
                        snprintf(bildirim, sizeof(bildirim), "Kapi kilitli! Once anahtari bul.");
                        bildirimSure = 2.0f;
                    } else if (oyuncu.can < oncekiCan) {
                        snprintf(bildirim, sizeof(bildirim), "Tuzak! Can -%d", oncekiCan - oyuncu.can);
                        bildirimSure = 2.0f;
                    } else if (oyuncu.envanterSayaci > oncekiHazine) {
                        snprintf(bildirim, sizeof(bildirim), "Hazine: %s", oyuncu.envanter[oyuncu.envanterSayaci - 1].isim);
                        bildirimSure = 2.0f;
                    } else if (oyuncu.anahtarSayisi > oncekiAnahtar) {
                        snprintf(bildirim, sizeof(bildirim), "Anahtar alindi!");
                        bildirimSure = 2.0f;
                    }

                    // Kilitli kapiya ulasildi (anahtar vardi)
                    if (hareketEtti && harita[oyuncu.satir][oyuncu.sutun] == 9) {
                        if (aktifBolum < TOPLAM_BOLUM) {
                            // Bolum gecildi: rapor yaz, sonraki bolumu yukle (can ve envanter korunur)
                            RaporKaydet(RAPOR_DOSYASI, aktifBolum, oyuncu);
                            okunanSatirSayisi = GecmisSkorlariOku(RAPOR_DOSYASI, kayitSatirlari);
                            aktifBolum++;
                            haritaOkundu = BolumuYukle(aktifBolum, harita, &oyuncu, hataMesaji);
                            oyuncu.kalanHamle = BASLANGIC_HAMLE;
                            oyuncu.anahtarSayisi = 0;
                            snprintf(bildirim, sizeof(bildirim), "Bolum %d tamam! Rapor kaydedildi.", aktifBolum - 1);
                            bildirimSure = 3.0f;
                        } else {
                            kapiyaUlastiMi = true;   // son bolum -> oyun kazanildi
                        }
                    }
                }
            }

            // Oyun bitis kontrolu; bitis aninda rapor otomatik yazilir
            OyunDurumu oncekiDurum = mevcutDurum;
            OyunDurumunuGuncelle(&oyuncu, &mevcutDurum, &kazandiMi, kapiyaUlastiMi);
            if (oncekiDurum == DURUM_OYNANIYOR && mevcutDurum == DURUM_OYUN_BITTI) {
                RaporKaydet(RAPOR_DOSYASI, aktifBolum, oyuncu);
                okunanSatirSayisi = GecmisSkorlariOku(RAPOR_DOSYASI, kayitSatirlari);
                envanterAcik = false;
            }
        } else if (mevcutDurum == DURUM_OYUN_BITTI) {
            // [R]: bastan oyna (Bolum 1), [B]: baslik ekranina don
            if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_B)) {
                OyuncuyuSifirla(&oyuncu);
                aktifBolum = 1;
                haritaOkundu = BolumuYukle(aktifBolum, harita, &oyuncu, hataMesaji);
                kazandiMi = false;
                kapiyaUlastiMi = false;
                envanterAcik = false;
                mevcutDurum = IsKeyPressed(KEY_R) ? DURUM_OYNANIYOR : DURUM_BASLIK;
            }
        }

        // ---------------- CIZIM ----------------
        BeginDrawing();
            ClearBackground(arkaPlanKoyu);

            if (mevcutDurum == DURUM_BASLIK) {
                BaslikEkraniCiz(texOyuncu, texSandik, texAnahtar, SonKayitBasligi(kayitSatirlari, okunanSatirSayisi));
            } else if (mevcutDurum == DURUM_OYNANIYOR) {
                if (!haritaOkundu) {
                    DrawText(hataMesaji, 140, 280, 24, RED);
                    DrawText("Dosyayi duzeltip [1] veya [2] ile bolumu yeniden yukle.", 140, 320, 20, LIGHTGRAY);
                } else {
                    for (int i = 0; i < SATIR; i++) {
                        for (int j = 0; j < SUTUN; j++) {
                            int x = 25 + j * KARE_BOYUT;
                            int y = 60 + i * KARE_BOYUT;

                            // Zemin
                            if (texZemin.id > 0) KareCiz(texZemin, x, y, KARE_BOYUT, zeminTon);
                            else DrawRectangle(x, y, KARE_BOYUT - 1, KARE_BOYUT - 1, DARKGREEN);

                            if (harita[i][j] == 1) {
                                // Duvar
                                if (texDuvar.id > 0) KareCiz(texDuvar, x, y, KARE_BOYUT, WHITE);
                                else DrawRectangle(x, y, KARE_BOYUT, KARE_BOYUT, DARKGRAY);
                            } else if (harita[i][j] == 2) {
                                // Lav Tuzagi
                                if (texTuzak.id > 0) {
                                    KareCiz(texTuzak, x, y, KARE_BOYUT, WHITE);
                                } else {
                                    DrawRectangle(x + 4, y + 4, KARE_BOYUT - 8, KARE_BOYUT - 8, lavDisKirmizi);
                                    DrawRectangle(x + 10, y + 10, KARE_BOYUT - 20, KARE_BOYUT - 20, lavIcTuruncu);
                                    DrawCircle(x + KARE_BOYUT / 2, y + KARE_BOYUT / 2, 8, lavParlakSari);
                                }
                            } else if (harita[i][j] == 3) {
                                // Hazine Sandigi
                                if (texSandik.id > 0) KareCiz(texSandik, x, y, KARE_BOYUT, WHITE);
                                else DrawCircle(x + KARE_BOYUT / 2, y + KARE_BOYUT / 2, 14, GOLD);
                            } else if (harita[i][j] == 4) {
                                // Anahtar
                                if (texAnahtar.id > 0) KareCiz(texAnahtar, x, y, KARE_BOYUT, WHITE);
                                else DrawCircle(x + KARE_BOYUT / 2, y + KARE_BOYUT / 2, 12, SKYBLUE);
                            } else if (harita[i][j] == 9) {
                                // Cikis Kapisi
                                if (texKapi.id > 0) KareCiz(texKapi, x, y, KARE_BOYUT, WHITE);
                                else DrawRectangle(x + 4, y + 4, KARE_BOYUT - 8, KARE_BOYUT - 8, PURPLE);
                            }
                        }
                    }

                    // Oyuncu (Mesaleli Kasif)
                    int ox = 25 + oyuncu.sutun * KARE_BOYUT;
                    int oy = 60 + oyuncu.satir * KARE_BOYUT;
                    DrawCircle(ox + KARE_BOYUT / 2, oy + KARE_BOYUT / 2, 28, Fade(ORANGE, 0.25f));
                    if (texOyuncu.id > 0) KareCiz(texOyuncu, ox, oy, KARE_BOYUT, WHITE);
                    else DrawCircle(ox + KARE_BOYUT / 2, oy + KARE_BOYUT / 2, 18, GREEN);

                    // Envanter / Bubble Sort paneli (harita uzerinde)
                    if (envanterAcik) EnvanterPaneliCiz(&oyuncu, siraliEnvanter, siralamaKriteri, takasSayisi, karsilastirmaSayisi);

                    OyunHUDCiz(oyuncu, aktifBolum, texAnahtar);
                    DrawText("[W A S D] Hareket  |  [I] Envanter  |  [1] [2] Bolum Sec",
                             25, 715, 21, altBilgiYesil);

                    // SAG PANEL: Rulo Antik Parsomen (dosyadan okunan gecmis kayitlar)
                    DrawRectangle(1005, 52, 445, 18, parsomonRulo);
                    DrawRectangle(1012, 70, 431, 615, parsomonZemin);
                    DrawRectangleLines(1012, 70, 431, 615, parsomonKenar);
                    DrawRectangle(1005, 685, 445, 18, parsomonRulo);

                    DrawText("MACERACI RAPOR PARSOMENI", 1040, 90, 20, parsomonYazi);
                    DrawLine(1030, 122, 1420, 122, parsomonCizgi);

                    RaporPaneliCiz(&oyuncu, aktifBolum, kayitSatirlari, okunanSatirSayisi);

                    if (bildirimSure > 0.0f) {
                        DrawText(bildirim, 1020, 715, 19, kayitYesil);
                    }
                }
            } else if (mevcutDurum == DURUM_OYUN_BITTI) {
                OyunBittiEkraniCiz(oyuncu, kazandiMi, aktifBolum);
            }

            // Filigran: her ekranda gorunur (sol alt kose)
            DrawText("Ekip: Gizem ZEYBEK - Selin ORDUKAYA - Ulku Naz SAFFAK", 25, 760, 16, LIGHTGRAY);
        EndDrawing();
    }

    UnloadTexture(texZemin);
    UnloadTexture(texDuvar);
    UnloadTexture(texSandik);
    UnloadTexture(texTuzak);
    UnloadTexture(texAnahtar);
    UnloadTexture(texKapi);
    UnloadTexture(texOyuncu);

    CloseWindow();
    return 0;
}
