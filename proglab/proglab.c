#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h> //bu ve altindaki diger iki kutuphanenin kullanim amaci hatali giriste sonsuz dongu yasanmasini ve input alirken tasma yasanmasini onlemek
#include <limits.h>
#include <ctype.h>

typedef struct { //teknisyenimiz hakkindaki verileri tutacak struct yapisi
    int guncel_durum;
    int guncel_id;
    int gorev_kalan_sure;
    int top_calisma_sure;
    char guncel_konum[20];
    int geciste_kalan_sure;
    int kalan_quantum_sure; //round Robin icin quantum sayaci
} Teknisyen;

typedef enum {
    HENUZ_GELMEDI,
    BEKLIYOR,
    DEVAM_EDIYOR,
    TAMAMLANDI
} Durum;

typedef struct { //depoladigimiz gorev hakkindaki bilgileri tutacak struct
    int ID;
    int GELIS_ZAMANI;
    int SURE;
    int ONCELIK;
    char GOREV_TURU[40];
    char KONUM[20];
    int ilk_baslama_zamani;
    int bitis_zamani;
    int KALAN_SURE;
    Durum durum;
    int atanan_teknisyen;
} Gorev;


// tam sayi okuma
static int int_oku(const char *mesaj) {
    char buf[64];
    while (1) {
        printf("%s", mesaj);
        if (!fgets(buf, sizeof(buf), stdin)) {
            printf("\nGirdi sonlandi, cikiliyor.\n");
            exit(0);
        }
        if (strchr(buf, '\n') == NULL) {//satir cok uzunsa kalanini at
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
        }
        char *son;
        errno = 0;
        long v = strtol(buf, &son, 10);
        if (son == buf || errno == ERANGE || v > INT_MAX || v < INT_MIN) {
            printf("Gecersiz giris! Bir tam sayi giriniz.\n");
            continue;
        }
        while (isspace((unsigned char)*son)) son++; //bosluklari atliyoruz
        if (*son != '\0') {
            printf("Gecersiz giris! Bir tam sayi giriniz.\n");
            continue;
        }
        return (int)v; //sayiyi dondur
    }
}

//kullanicidan enter a basmasini bekleyen fonksiyon
static void enter_bekle(void) {
    char buf[64];
    if (!fgets(buf, sizeof(buf), stdin)) exit(0);
}

//secilen algoritmanin ismini yazi olarak dondurur
static const char *algo_adi(int algo) {
    switch (algo) {
        case 1: return "Shortest Job";
        case 2: return "Priority";
        case 3: return "Round Robin";
        case 4: return "Kendi Algoritmamiz";
        default: return "?";
    }
}

//dogrulama fonksiyonu
bool gorev_dogrula(Gorev *gorev_parametre, Gorev gorev_temp, int gorev_say, int satir_no, int veri_say) {
    if (veri_say != 6) {
        printf("Satir %d Hata: Gecersiz veri formati (Eksik veya fazla veri).\n", satir_no);
        return false;
    }
    if (gorev_temp.ID <= 0) {
        printf("Satir %d Hata: Gecersiz ID degeri (Pozitif tam sayi olmalidir).\n", satir_no);
        return false;
    }
    if (gorev_temp.GELIS_ZAMANI < 0) {
        printf("Satir %d Hata: Gecersiz gelis zamani (Sifir veya daha buyuk bir tam sayi olmalidir).\n", satir_no);
        return false;
    }
    if (gorev_temp.SURE < 1) {
        printf("Satir %d Hata: Gecersiz gorev suresi (Sifirdan buyuk bir tam sayi olmalidir).\n", satir_no);
        return false;
    }
    if (!(gorev_temp.ONCELIK > 0 && gorev_temp.ONCELIK < 6)) {
        printf("Satir %d Hata: Gecersiz oncelik degeri (1 ile 5 arasinda olmalidir).\n", satir_no);
        return false;
    }
    if (strcmp(gorev_temp.KONUM, "LAB_A") != 0 &&
        strcmp(gorev_temp.KONUM, "LAB_B") != 0 &&
        strcmp(gorev_temp.KONUM, "DERSLIK_1") != 0 &&
        strcmp(gorev_temp.KONUM, "DERSLIK_2") != 0 &&
        strcmp(gorev_temp.KONUM, "DERSLIK_3") != 0) {
        printf("Satir %d Hata: Gecersiz konum bilgisi (%s)! Tanimli laboratuvar/derslik girilmelidir.\n",
               satir_no, gorev_temp.KONUM);
        return false;
    }
    for (int i = 0; i < gorev_say; i++) {
        if (gorev_parametre[i].ID == gorev_temp.ID) {
            printf("Satir %d Hata: ID %d zaten kullaniliyor. ID'ler benzersiz olmalidir.\n", satir_no, gorev_temp.ID);
            return false;
        }
    }
    return true;
}

//dosyadan gorev okuma fonksiyonu
int gorevler(Gorev *gorev_parametre, FILE *dosya) {
    char satir[256];
    int satir_no = 0;
    int i = 0;

    while (fgets(satir, sizeof(satir), dosya)) {
        satir_no++;
        char *p = satir;
        while (*p == ' ' || *p == '\t') p++;

        //bos satirlari ve # ile baslayan yorum satirlarini atla
        if (*p == '\n' || *p == '\0' || *p == '#' || *p == '\r')
            continue;

        Gorev gorev_temp;
        char konum1[20] = "", konum2[20] = "", fazlalik[20] = "";

        //satirdaki verileri parcalayip gecici degiskenlere aliyoruz
        int okunan = sscanf(satir, "%d %d %d %d %39s %19s %19s %19s",
                           &gorev_temp.ID,
                           &gorev_temp.GELIS_ZAMANI,
                           &gorev_temp.SURE,
                           &gorev_temp.ONCELIK,
                           gorev_temp.GOREV_TURU,
                           konum1,
                           konum2,
                           fazlalik);

        int veri_say = okunan;

        //konum kelimesi boslukluysa birlestiriyoruz
        if (okunan==7 && (strcmp(konum1, "LAB") == 0 || strcmp(konum1, "DERSLIK")== 0)) {
            snprintf(gorev_temp.KONUM, sizeof(gorev_temp.KONUM),"%s_%s", konum1, konum2);
            veri_say = 6;
        }
        else if (okunan>=6) {
            strcpy(gorev_temp.KONUM, konum1);
        }

        //hatali degilse asil listeye kaydediyoruz
        if (gorev_dogrula(gorev_parametre, gorev_temp, i, satir_no, veri_say)) {
            gorev_parametre[i] = gorev_temp;
            gorev_parametre[i].KALAN_SURE = gorev_parametre[i].SURE;
            gorev_parametre[i].durum = HENUZ_GELMEDI;
            gorev_parametre[i].atanan_teknisyen = -1;
            gorev_parametre[i].ilk_baslama_zamani = -1;
            gorev_parametre[i].bitis_zamani = -1;
            i++;
        }
    }
    return i;
}

//shortest job first atama fonksiyonu
void sjf_atama_yap(int sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {

    for (int i = 0; i < gorev_say; i++) {//gorevleri tek tek kontrol edip gelis zamani gelmis olanlari HENUZ_GELMEDI durumundan BEKLIYOR durumuna alir
        if (gorev[i].durum == HENUZ_GELMEDI && gorev[i].GELIS_ZAMANI <= sanalzaman) {
            gorev[i].durum = BEKLIYOR;
        }
    }

    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum == 0) {//kontrol ettigimiz teknisyen bostaysa
            int en_kisa_indeks = -1;

            for (int i = 0; i < gorev_say; i++) {//butun gorevleri kontrol edip en kisa sureye gore siralama dongusu
                if (gorev[i].durum == BEKLIYOR) {
                    if (en_kisa_indeks == -1 || gorev[i].SURE < gorev[en_kisa_indeks].SURE) {//kontrol ettigimiz gorevin suresi daha onceki en kisa sureli gorevden daha kisa ise
                        en_kisa_indeks = i;
                    }
                    else if (gorev[i].SURE == gorev[en_kisa_indeks].SURE) {//eger sureleri esit ise
                        if (gorev[i].GELIS_ZAMANI < gorev[en_kisa_indeks].GELIS_ZAMANI) {//gelis zamani daha erken olan oncelikli
                            en_kisa_indeks = i;
                        }
                        else if (gorev[i].GELIS_ZAMANI == gorev[en_kisa_indeks].GELIS_ZAMANI) {//eger gelis zamanlari da esit ise
                            if (gorev[i].ID < gorev[en_kisa_indeks].ID) {//id si daha kucuk olan oncelikli
                                en_kisa_indeks = i;
                            }
                        }
                    }
                }
            }

            if (en_kisa_indeks != -1) {
                if(strcmp(t[tek].guncel_konum,"BOS") == 0 || strcmp(t[tek].guncel_konum,gorev[en_kisa_indeks].KONUM) == 0) {//teknisyen bostaysa VEYA teknisyen gorev ile ayni konumda ise
                    gorev[en_kisa_indeks].durum = DEVAM_EDIYOR;
                    gorev[en_kisa_indeks].atanan_teknisyen = tek;
                    if (gorev[en_kisa_indeks].ilk_baslama_zamani == -1) {//gorevin ilk baslama zamani kaydedilir
                        gorev[en_kisa_indeks].ilk_baslama_zamani = sanalzaman;
                    }
                    //teknisyen atamalari yapilir
                    t[tek].guncel_durum = 1;
                    t[tek].guncel_id = gorev[en_kisa_indeks].ID;
                    t[tek].gorev_kalan_sure = gorev[en_kisa_indeks].KALAN_SURE;
                    strcpy(t[tek].guncel_konum, gorev[en_kisa_indeks].KONUM);
                }
                else {//eger teknisyen bosta degilse VE gorevle farkli konumda ise
                    gorev[en_kisa_indeks].atanan_teknisyen = tek;
                    gorev[en_kisa_indeks].durum = DEVAM_EDIYOR;
                    t[tek].guncel_durum = 2;//teknisyen gecis durumuna alinir
                    t[tek].geciste_kalan_sure = 1;//gecis icin 1 sanal zamanlik cezasi yazilir
                    t[tek].guncel_id = gorev[en_kisa_indeks].ID;
                    strcpy(t[tek].guncel_konum, gorev[en_kisa_indeks].KONUM);
                    t[tek].gorev_kalan_sure = gorev[en_kisa_indeks].KALAN_SURE;
                }
            }
        }
    }
}

//shortest job first fonksiyonu
void shortest_job(int *sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {
    (*sanalzaman)++; //sanal zamani ilerlet

    for (int tek = 0; tek < 4; tek++) {
        if(t[tek].guncel_durum == 2) {//teknisyen gecis durumunda ise gecis icin kalan suresini sifirla
            t[tek].geciste_kalan_sure--;

            if(t[tek].geciste_kalan_sure == 0) {//gecisi tamamlandiysa durumunu mesgule al
                t[tek].guncel_durum = 1;
            }

            int g_indeks = -1;
            for (int i = 0; i < gorev_say; i++) {//teknisyenin mesgul oldugu gorevin indeksini bulur
                if (gorev[i].ID == t[tek].guncel_id) {
                    g_indeks = i;
                    break;
                }
            }
            if (g_indeks != -1 && gorev[g_indeks].ilk_baslama_zamani == -1) {//ilk baslama zamanini kaydeder
                gorev[g_indeks].ilk_baslama_zamani = *sanalzaman;
            }
        }
        else if (t[tek].guncel_durum == 1) {//teknisyen mesgul durumda ise
            int g_indeks = -1;
            for (int i = 0; i < gorev_say; i++) {//teknisyenin uzerinde calistigi gorevin id si ve kacinci sirada oldugu kontrolu
                if (gorev[i].ID == t[tek].guncel_id) {
                    g_indeks = i;
                    break;
                }
            }

            if (g_indeks != -1) {//sanal zaman ilerledikce gorevin kalan suresi azaltilir ve bitti mi diye kontrol edilir eger bittiyse teknisyen bosa cikarilir
                gorev[g_indeks].KALAN_SURE--;
                t[tek].gorev_kalan_sure--;
                t[tek].top_calisma_sure++;

                if (gorev[g_indeks].KALAN_SURE == 0) {
                    gorev[g_indeks].durum = TAMAMLANDI;
                    gorev[g_indeks].bitis_zamani = *sanalzaman;
                    t[tek].guncel_durum = 0;
                    t[tek].guncel_id = -1;
                    t[tek].gorev_kalan_sure = 0;
                }
            }
        }
    }
    sjf_atama_yap(*sanalzaman, gorev, gorev_say, t);//atama yap fonksiyonu cagrilir atamalar yapilir
}

//priority atama fonksiyonu
void p_atama_yap(int sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {

    for (int i = 0; i < gorev_say; i++) {//gorevleri kontrol eder gelis zamani gelen gorevleri BEKLIYOR durumuna alir
        if (gorev[i].durum == HENUZ_GELMEDI && gorev[i].GELIS_ZAMANI <= sanalzaman) {
            gorev[i].durum = BEKLIYOR;
        }
    }

    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum == 0) {//eger kontrol ettigimiz teknisyen bostaysa

            int en_oncelikli_indeks = -1;//en oncelikli olan gorevi bulmak icin kullanacagimiz int degiskeni

            for (int i = 0; i < gorev_say; i++) {
                if (gorev[i].durum == BEKLIYOR) {//kontrol ettigimiz gorev BEKLIYOR durumundaysa
                    if (en_oncelikli_indeks == -1 || gorev[i].ONCELIK < gorev[en_oncelikli_indeks].ONCELIK) {//kontrol ettigimiz gorev daha onceki en oncelikli gorevden daha oncelikli ise
                        en_oncelikli_indeks = i;
                    }
                    else if (gorev[i].ONCELIK == gorev[en_oncelikli_indeks].ONCELIK) {//oncelik rakamlari esit ise
                        if (gorev[i].GELIS_ZAMANI < gorev[en_oncelikli_indeks].GELIS_ZAMANI) {//gelis zamani daha once olan oncelikli
                            en_oncelikli_indeks = i;
                        }
                        else if (gorev[i].GELIS_ZAMANI == gorev[en_oncelikli_indeks].GELIS_ZAMANI) {//gelis zamanlari da esit ise
                            if (gorev[i].ID < gorev[en_oncelikli_indeks].ID) {//id si daha kucuk olan oncelikli
                                en_oncelikli_indeks = i;
                            }
                        }
                    }
                }
            }

            if (en_oncelikli_indeks != -1) {
                if(strcmp(t[tek].guncel_konum,"BOS") == 0 || strcmp(t[tek].guncel_konum,gorev[en_oncelikli_indeks].KONUM) == 0) {//eger teknisyenin guncel konumu BOS ise VEYA teknisyen gorev ile ayni konumda ise
                    gorev[en_oncelikli_indeks].durum = DEVAM_EDIYOR;
                    gorev[en_oncelikli_indeks].atanan_teknisyen = tek;
                    if (gorev[en_oncelikli_indeks].ilk_baslama_zamani == -1) {//gorevin ilk baslama zamani kaydedilir
                        gorev[en_oncelikli_indeks].ilk_baslama_zamani = sanalzaman;
                    }
                    //teknisyene atamalari yapilir
                    t[tek].guncel_durum = 1;
                    t[tek].guncel_id = gorev[en_oncelikli_indeks].ID;
                    t[tek].gorev_kalan_sure = gorev[en_oncelikli_indeks].KALAN_SURE;
                    strcpy(t[tek].guncel_konum, gorev[en_oncelikli_indeks].KONUM);
                }
                else {//eger teknisyenin konumu BOS degilse VE gorev ile ayni konumda degilse
                    gorev[en_oncelikli_indeks].atanan_teknisyen = tek;
                    gorev[en_oncelikli_indeks].durum = DEVAM_EDIYOR;
                    t[tek].guncel_durum = 2;//teknisyeni gecis durumuna aliriz
                    t[tek].geciste_kalan_sure = 1;//gecis suresi cezasi yazilir
                    t[tek].guncel_id = gorev[en_oncelikli_indeks].ID;
                    strcpy(t[tek].guncel_konum, gorev[en_oncelikli_indeks].KONUM);
                    t[tek].gorev_kalan_sure = gorev[en_oncelikli_indeks].KALAN_SURE;
                }
            }
        }
    }
}

//priority fonksiyonu
void priority(int *sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {
    (*sanalzaman)++;//sanal zamani bir birim ilerlet

    for (int tek = 0; tek < 4; tek++) {
        if(t[tek].guncel_durum == 2) {//eger teknisyen gecis durumunda ise
            t[tek].geciste_kalan_sure--;
            if(t[tek].geciste_kalan_sure == 0) {//eger gecis tamamlandi ise
                t[tek].guncel_durum = 1;//teknisyen mesgul durumuna alinir
            }

            int g_indeks = -1;
            for (int i = 0; i < gorev_say; i++) {//teknisyenin mesgul oldugu gorevin indeksini bulur
                if (gorev[i].ID == t[tek].guncel_id) {
                    g_indeks = i;
                    break;
                }
            }

            if (g_indeks != -1 && gorev[g_indeks].ilk_baslama_zamani == -1) {//gorevin ilk baslama zamani kaydedilir
                gorev[g_indeks].ilk_baslama_zamani = *sanalzaman;
            }
        }
        else if (t[tek].guncel_durum == 1) {//eger teknisyen mesgul durumdaysa
            int g_indeks = -1;
            for (int i = 0; i < gorev_say; i++) {//teknisyenin mesgul oldugu gorevin indeksini bulur
                if (gorev[i].ID == t[tek].guncel_id) {
                    g_indeks = i;
                    break;
                }
            }

            if (g_indeks != -1) {//sanal zamanin ilerlemesine bagli olarak kalan sure azaltilir ve gorev bitti mi diye kontrol edilir
                gorev[g_indeks].KALAN_SURE--;
                t[tek].gorev_kalan_sure--;
                t[tek].top_calisma_sure++;

                if (gorev[g_indeks].KALAN_SURE == 0) {//eger gorev bittiyse bitis zamani kaydedilir ve durumu TAMAMLANDI olarak degistirilir
                    gorev[g_indeks].durum = TAMAMLANDI;
                    gorev[g_indeks].bitis_zamani = *sanalzaman;
                    t[tek].guncel_durum = 0;
                    t[tek].guncel_id = -1;
                    t[tek].gorev_kalan_sure = 0;
                }
            }
        }
    }
    p_atama_yap(*sanalzaman, gorev, gorev_say, t);//atama fonksiyonu cagrilir ve atamalar gerceklestirilir
}

//yeni gelen gorevleri BEKLIYOR yapan ID ye gore siralayan kuyrugun sonuna ekleyen fonksiyon
static void yeni_gelenleri_kuyruga_ekle(int sanalzaman, Gorev *gorev, int gorev_say, int *kuyruk, int *kuyruk_sayisi) {
    int *yeni = malloc(gorev_say * sizeof(int));
    if (yeni == NULL) { printf("Bellek hatasi!\n"); exit(1); }
    int n = 0;

    for (int i = 0; i < gorev_say; i++) {
        if (gorev[i].durum == HENUZ_GELMEDI && gorev[i].GELIS_ZAMANI <= sanalzaman) {
            gorev[i].durum = BEKLIYOR;
            yeni[n++] = i;
        }
    }
    //insertion sort (ID'ye gore artan)
    for (int i = 1; i < n; i++) {
        int k = yeni[i];
        int j = i - 1;
        while (j >= 0 && gorev[yeni[j]].ID > gorev[k].ID) {
            yeni[j + 1] = yeni[j];
            j--;
        }
        yeni[j + 1] = k;
    }
    for (int i = 0; i < n; i++)
        kuyruk[(*kuyruk_sayisi)++] = yeni[i];

    free(yeni);
}

//bos teknisyenlere kuyruktan sirayla gorev atayan fonksiyon
static void rr_ata(int sanalzaman, Gorev *gorev, Teknisyen *t, int quantum_suresi, int *kuyruk, int *kuyruk_sayisi) {
    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum == 0 && *kuyruk_sayisi > 0) {
            int idx = kuyruk[0];
            memmove(kuyruk, kuyruk + 1, (*kuyruk_sayisi - 1) * sizeof(int));
            (*kuyruk_sayisi)--;

            gorev[idx].durum = DEVAM_EDIYOR;
            gorev[idx].atanan_teknisyen = tek;
            if (gorev[idx].ilk_baslama_zamani == -1)
                gorev[idx].ilk_baslama_zamani = sanalzaman;

            if (strcmp(t[tek].guncel_konum, "BOS") != 0 && strcmp(t[tek].guncel_konum, gorev[idx].KONUM) != 0)
                t[tek].geciste_kalan_sure = 1;
            else
                t[tek].geciste_kalan_sure = 0;

            strcpy(t[tek].guncel_konum, gorev[idx].KONUM);   //konum guncellenmeli
            t[tek].guncel_durum = 1;
            t[tek].guncel_id = gorev[idx].ID;
            t[tek].gorev_kalan_sure = gorev[idx].KALAN_SURE;
            t[tek].kalan_quantum_sure = quantum_suresi;
        }
    }
}

//round robin 0 zamani atama fonksiyonu
void rr_ilk_atama(int sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t, int quantum_suresi, int *rr_kuyruk, int *kuyruk_sayisi) {
    yeni_gelenleri_kuyruga_ekle(sanalzaman, gorev, gorev_say, rr_kuyruk, kuyruk_sayisi);
    rr_ata(sanalzaman, gorev, t, quantum_suresi, rr_kuyruk, kuyruk_sayisi);
}

void round_robin(int *sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t, int quantum_suresi, int *rr_kuyruk, int *kuyruk_sayisi) {

    //bir birim calisma (gecis suresinde gorev ilerlemez quantum islemez)
    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum == 1) {//kontrol ettigimiz teknisyen mesgul durumda ise
            if (t[tek].geciste_kalan_sure > 0) {//kontrol ettigimiz teknisyenin gecis suresi cezasi var ise
                t[tek].geciste_kalan_sure--;
            } else {
                int g = -1;
                for (int i = 0; i < gorev_say; i++)//teknisyenin uzerinde calistigi gorevin indeksini bulma algoritmasi
                    if (gorev[i].ID == t[tek].guncel_id) { g = i; break; }
                if (g != -1) {
                    gorev[g].KALAN_SURE--;
                    t[tek].gorev_kalan_sure--;
                    t[tek].top_calisma_sure++;
                    t[tek].kalan_quantum_sure--;
                }
            }
        }
    }

    (*sanalzaman)++;//sanal zamani bir ilerlet

    //biten veya quantumu dolan gorevleri teknisyenden ayir
    int atilan[4] = {-1, -1, -1, -1};
    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum == 1) {//eger teknisyen mesgul ise
            int g = -1;
            for (int i = 0; i < gorev_say; i++)
                if (gorev[i].ID == t[tek].guncel_id) { g = i; break; }
            if (g == -1) continue;

            if (gorev[g].KALAN_SURE == 0) {
                gorev[g].durum = TAMAMLANDI;
                gorev[g].bitis_zamani = *sanalzaman;
                t[tek].guncel_durum = 0;
                t[tek].guncel_id = -1;
                t[tek].gorev_kalan_sure = 0;
                t[tek].kalan_quantum_sure = 0;
            }
            else if (t[tek].kalan_quantum_sure == 0) {
                gorev[g].durum = BEKLIYOR;
                gorev[g].atanan_teknisyen = -1;
                atilan[tek] = g;
                t[tek].guncel_durum = 0;
                t[tek].guncel_id = -1;
                t[tek].gorev_kalan_sure = 0;
            }
        }
    }

    // once yeni gelenler sonra quantum dolanlar
    yeni_gelenleri_kuyruga_ekle(*sanalzaman, gorev, gorev_say, rr_kuyruk, kuyruk_sayisi);
    for (int tek = 0; tek < 4; tek++)
        if (atilan[tek] != -1)
            rr_kuyruk[(*kuyruk_sayisi)++] = atilan[tek];

    //atama
    rr_ata(*sanalzaman, gorev, t, quantum_suresi, rr_kuyruk, kuyruk_sayisi);
}

//kendi algoritmamiz konum duyarli
static int konum_no(const char *k) {
    static const char *adlar[5] = {"LAB_A", "LAB_B", "DERSLIK_1", "DERSLIK_2", "DERSLIK_3"};
    for (int i = 0; i < 5; i++)
        if (strcmp(k, adlar[i]) == 0) return i;
    return 0;
}

//a b den daha iyi aday mi kontrolu
static bool lpt_daha_iyi(Gorev *a, Gorev *b) {
    if (a->SURE != b->SURE) return a->SURE > b->SURE;
    if (a->GELIS_ZAMANI != b->GELIS_ZAMANI) return a->GELIS_ZAMANI < b->GELIS_ZAMANI;
    return a->ID < b->ID;
}

static int kendi_gorev_sec(int sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t, int tek) {
    // teknisyenin bulundugu konumda bekleyen gorev varsa en uzununu sec
    bool konumlu = strcmp(t[tek].guncel_konum, "BOS") != 0;
    int sayi[5] = {0, 0, 0, 0, 0};
    int en_iyi = -1;
    for (int i = 0; i < gorev_say; i++) {
        if (gorev[i].durum != BEKLIYOR) continue;
        sayi[konum_no(gorev[i].KONUM)]++;
        if (konumlu && strcmp(gorev[i].KONUM, t[tek].guncel_konum) == 0)
            if (en_iyi == -1 || lpt_daha_iyi(&gorev[i], &gorev[en_iyi])) en_iyi = i;
    }
    if (en_iyi != -1) return en_iyi;

    //gorev yoksa en cok bekleyen gorevin oldugu konuma gec ve orada en uzun gorevi sec
    int hedef = -1;
    for (int k = 0; k < 5; k++)
        if (sayi[k] > 0 && (hedef == -1 || sayi[k] > sayi[hedef])) hedef = k;
    if (hedef == -1) return -1;//bekleyen gorev yok

    for (int i = 0; i < gorev_say; i++) {
        if (gorev[i].durum == BEKLIYOR && konum_no(gorev[i].KONUM) == hedef)
            if (en_iyi == -1 || lpt_daha_iyi(&gorev[i], &gorev[en_iyi])) en_iyi = i;
    }
    return en_iyi;
}

//kendi algoritmamizin atamalarini yapan fonksiyon
void kendi_algoritmamiz_atama(int sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {
    //gelmis TUM gorevler bekleyen havuza girer bekleyenler kaybolmaz
    for (int i = 0; i < gorev_say; i++)
        if (gorev[i].durum == HENUZ_GELMEDI && gorev[i].GELIS_ZAMANI <= sanalzaman)
            gorev[i].durum = BEKLIYOR;

    for (int tek = 0; tek < 4; tek++) {
        if (t[tek].guncel_durum != 0) continue;
        int idx = kendi_gorev_sec(sanalzaman, gorev, gorev_say, t, tek);
        if (idx == -1) break;//bekleyen gorev kalmadi

        //konum farkliysa ceza yaz
        bool ceza = strcmp(t[tek].guncel_konum, "BOS") != 0 &&
                    strcmp(t[tek].guncel_konum, gorev[idx].KONUM) != 0;

        gorev[idx].durum = DEVAM_EDIYOR;
        gorev[idx].atanan_teknisyen = tek;
        t[tek].guncel_id = gorev[idx].ID;
        t[tek].gorev_kalan_sure = gorev[idx].KALAN_SURE;
        strcpy(t[tek].guncel_konum, gorev[idx].KONUM);

        if (ceza) {
            t[tek].guncel_durum = 2; //gecise aliyoruz
            t[tek].geciste_kalan_sure = 1;
        } else {
            t[tek].guncel_durum = 1; //direkt basliyor
            t[tek].geciste_kalan_sure = 0;
            if (gorev[idx].ilk_baslama_zamani == -1)
                gorev[idx].ilk_baslama_zamani = sanalzaman;
        }
    }
}

//kendi algoritmamiz fonksiyonu
void kendi_algoritmamiz(int *sanalzaman, Gorev *gorev, int gorev_say, Teknisyen *t) {
    (*sanalzaman)++; //sanal zamani bir birim ilerlet

    for (int tek = 0; tek < 4; tek++) {
        int g = -1;
        if (t[tek].guncel_durum != 0)
            for (int i = 0; i < gorev_say; i++)
                if (gorev[i].ID == t[tek].guncel_id) { g = i; break; }

        if (t[tek].guncel_durum == 2) { //gecis durumundaysa suresini dusuyoruz
            t[tek].geciste_kalan_sure--;
            if (t[tek].geciste_kalan_sure == 0) t[tek].guncel_durum = 1; //gecis bitince mesgule cek
            if (g != -1 && gorev[g].ilk_baslama_zamani == -1)
                gorev[g].ilk_baslama_zamani = *sanalzaman;
        }
        else if (t[tek].guncel_durum == 1 && g != -1) { //mesgulse gorevin suresini azalt
            gorev[g].KALAN_SURE--;
            t[tek].gorev_kalan_sure--;
            t[tek].top_calisma_sure++;
            if (gorev[g].KALAN_SURE == 0) { //gorev bittiyse her seyi sifirla ve durumu tamamlandi yap
                gorev[g].durum = TAMAMLANDI;
                gorev[g].bitis_zamani = *sanalzaman;
                t[tek].guncel_durum = 0;
                t[tek].guncel_id = -1;
                t[tek].gorev_kalan_sure = 0;
            }
        }
    }
    kendi_algoritmamiz_atama(*sanalzaman, gorev, gorev_say, t);
}

//teknisyen durumlarini anlik listeleme
void teknisyen_durumu_goster(Teknisyen *t, int sanal_zaman) {
    printf("\n=== Sanal Zaman: %d | Teknisyen Durumlari ===\n", sanal_zaman);
    printf("%-10s | %-12s | %-10s | %-12s | %-15s\n",
           "Teknisyen", "Durum", "Gorev ID", "Kalan Sure", "Toplam Calisma");
    printf("----------------------------------------------------------------------\n");
    for (int i = 0; i < 4; i++) {
        char durum_str[15];
        char id_str[10];
        if (t[i].guncel_durum == 0) {
            strcpy(durum_str, "Bosta");
            strcpy(id_str, "-");
        }
        else if(t[i].guncel_durum == 2 ||t[i].geciste_kalan_sure > 0 ) {
            strcpy(durum_str, "Geciste");
            sprintf(id_str, "%d", t[i].guncel_id);
        }
        else {
            strcpy(durum_str, "Calisiyor");
            sprintf(id_str, "%d", t[i].guncel_id);
        }
        printf("T%-9d | %-12s | %-10s | %-12d | %-15d\n",
               i + 1, durum_str, id_str, t[i].gorev_kalan_sure, t[i].top_calisma_sure);
    }
}

//simulasyonu ilk haline cevirme fonksiyonu
void simulasyonu_sifirla(Gorev *gorev, int gorev_say, Teknisyen *t, int *sanal_zaman) {
    *sanal_zaman = 0;
    for (int i = 0; i < 4; i++) { //teknisyenleri sifirlar
        t[i].guncel_durum = 0;
        t[i].guncel_id = -1;
        t[i].gorev_kalan_sure = 0;
        t[i].top_calisma_sure = 0;
        t[i].kalan_quantum_sure = 0;
        strcpy(t[i].guncel_konum, "BOS");
        t[i].geciste_kalan_sure = 0;
    }
    for (int i = 0; i < gorev_say; i++) { //gorevleri basa sarar
        gorev[i].KALAN_SURE = gorev[i].SURE;
        gorev[i].durum = HENUZ_GELMEDI;
        gorev[i].atanan_teknisyen = -1;
        gorev[i].ilk_baslama_zamani = -1;
        gorev[i].bitis_zamani = -1;
    }
}

//sistemdeki butun gorevleri ekrana yazdiran fonksiyon
void tum_gorevleri_listele(Gorev *gorev, int gorev_say) {
    printf("\n%-5s | %-12s | %-5s | %-7s | %-15s | %-10s | %-10s\n",
           "ID", "Gelis Zamani", "Sure", "Oncelik", "Durum", "Kalan Sure", "Teknisyen");
    printf("--------------------------------------------------------------------------------------\n");

    for (int i = 0; i < gorev_say; i++) {
        char durum_metni[20]; //duruma gore string atiyoruz
        switch (gorev[i].durum) {
            case HENUZ_GELMEDI: strcpy(durum_metni, "Henuz Gelmedi"); break;
            case BEKLIYOR:      strcpy(durum_metni, "Bekliyor"); break;
            case DEVAM_EDIYOR:  strcpy(durum_metni, "Devam Ediyor"); break;
            case TAMAMLANDI:    strcpy(durum_metni, "Tamamlandi"); break;
            default:            strcpy(durum_metni, "Bilinmiyor"); break;
        }

        char teknisyen_metni[10];
        if (gorev[i].atanan_teknisyen == -1) {
            strcpy(teknisyen_metni, "-");
        } else {
            sprintf(teknisyen_metni, "T%d", gorev[i].atanan_teknisyen + 1);
        }

        printf("%-5d | %-12d | %-5d | %-7d | %-15s | %-10d | %-10s\n",
               gorev[i].ID,
               gorev[i].GELIS_ZAMANI,
               gorev[i].SURE,
               gorev[i].ONCELIK,
               durum_metni,
               gorev[i].KALAN_SURE,
               teknisyen_metni);

        //ekran kayip gitmesin diye 20 satirda bir durduruyoruz
        if ((i + 1) % 20 == 0 && (i + 1) < gorev_say) {
            printf("\nDevam etmek icin Enter'a basin...\n");
            enter_bekle();

            printf("\n%-5s | %-12s | %-5s | %-7s | %-15s | %-10s | %-10s\n",
                   "ID", "Gelis Zamani", "Sure", "Oncelik", "Durum", "Kalan Sure", "Teknisyen");
            printf("--------------------------------------------------------------------------------------\n");
        }
    }
}

//istenilen duruma ozel gorevleri filtreleyip yazdirma
void duruma_gore_list(Gorev *gorev, int gorev_say) {
    int secim;

    while (1) {
        printf("\n ----------------------------------------- \n");
        printf("1. Bekleyen Gorevleri Listele\n");
        printf("2. Uzerinde Devam edilen Gorevleri Listele\n");
        printf("3. Tamamlanan Gorevleri Listele\n");
        printf("4. Sanal Zamana gore Henuz Sirasi gelmeyen Gorevleri Sirala\n");
        printf("5. Ana Menuye Don\n");
        secim = int_oku("Seciminizi giriniz: ");

        switch (secim) {
            case 1:
                printf("Bekleyen gorevler listelenecek...\n");
                for (int i = 0; i < gorev_say; i++) {
                    if (gorev[i].durum == BEKLIYOR) {
                        printf("ID: %d, GELIS_ZAMANI: %d, SURE: %d, ONCELIK: %d, DURUM: Bekliyor, KALAN_SURE: %d, ATANAN_TEKNISYEN: %d\n",
                               gorev[i].ID, gorev[i].GELIS_ZAMANI, gorev[i].SURE, gorev[i].ONCELIK, gorev[i].KALAN_SURE, gorev[i].atanan_teknisyen);
                    }
                }
                break;
            case 2:
                printf("Uzerinde devam edilen gorevler listelenecek...\n");
                for (int i = 0; i < gorev_say; i++) {
                    if (gorev[i].durum == DEVAM_EDIYOR) {
                        printf("ID: %d, GELIS_ZAMANI: %d, SURE: %d, ONCELIK: %d, DURUM: Devam Ediyor, KALAN_SURE: %d, ATANAN_TEKNISYEN: T%d\n",
                               gorev[i].ID, gorev[i].GELIS_ZAMANI, gorev[i].SURE, gorev[i].ONCELIK, gorev[i].KALAN_SURE, gorev[i].atanan_teknisyen + 1);
                    }
                }
                break;
            case 3:
                printf("Tamamlanan gorevler listelenecek...\n");
                for (int i = 0; i < gorev_say; i++) {
                    if (gorev[i].durum == TAMAMLANDI) {
                        printf("ID: %d, GELIS_ZAMANI: %d, SURE: %d, ONCELIK: %d, DURUM: Tamamlandi, BITIS_ZAMANI: %d, ATANAN_TEKNISYEN: T%d\n",
                               gorev[i].ID, gorev[i].GELIS_ZAMANI, gorev[i].SURE, gorev[i].ONCELIK, gorev[i].bitis_zamani, gorev[i].atanan_teknisyen + 1);
                    }
                }
                break;
            case 4:
                printf("Henuz sirasi gelmeyen gorevler listelenecek...\n");
                for (int i = 0; i < gorev_say; i++) {
                    if (gorev[i].durum == HENUZ_GELMEDI) {
                        printf("ID: %d, GELIS_ZAMANI: %d, SURE: %d, ONCELIK: %d, DURUM: Henuz Gelmedi, KALAN_SURE: %d, ATANAN_TEKNISYEN: %d\n",
                               gorev[i].ID, gorev[i].GELIS_ZAMANI, gorev[i].SURE, gorev[i].ONCELIK, gorev[i].KALAN_SURE, gorev[i].atanan_teknisyen);
                    }
                }
                break;
            case 5:
                printf("Ana menuye donuluyor...\n");
                return;
            default:
                printf("Gecerli bir secim yapiniz!\n");
        }
    }
}

//kullanicidan alinan id ye gore tek bi gorevin butun detaylarini yazdirma fonksiyonu
void id_sor_list(Gorev *gorev, int gorev_say) {
    int id = int_oku("Gorev ID'sini giriniz: ");
    for (int i = 0; i < gorev_say; i++) {
        if (gorev[i].ID == id) {
            printf("ID: %d\n GOREV_TURU: %s\n KONUM: %s\n GELIS_ZAMANI: %d\n SURE: %d\n ONCELIK: %d\n",
                   gorev[i].ID, gorev[i].GOREV_TURU, gorev[i].KONUM ,gorev[i].GELIS_ZAMANI, gorev[i].SURE, gorev[i].ONCELIK);

            switch (gorev[i].durum) {
                case HENUZ_GELMEDI: printf(" DURUM: Henuz Gelmedi\n"); break;
                case BEKLIYOR:      printf(" DURUM: Bekliyor\n"); break;
                case DEVAM_EDIYOR:  printf(" DURUM: Devam Ediyor\n"); break;
                case TAMAMLANDI:    printf(" DURUM: Tamamlandi\n"); break;
                default:            printf(" DURUM: Bilinmiyor\n"); break;
            }
            printf(" KALAN_SURE: %d\n", gorev[i].KALAN_SURE);

            if (gorev[i].atanan_teknisyen == -1) {
                printf(" ATANAN_TEKNISYEN: -\n");
            } else {
                printf(" ATANAN_TEKNISYEN: T%d\n", gorev[i].atanan_teknisyen + 1);
            }

            if (gorev[i].ilk_baslama_zamani == -1) {
                printf("ILK_BASLAMA_ZAMANI: -\n");
            } else {
                printf("ILK_BASLAMA_ZAMANI: %d\n", gorev[i].ilk_baslama_zamani);
            }

            if (gorev[i].bitis_zamani == -1) {
                printf("BITIS_ZAMANI: -\n");
            } else {
                printf("BITIS_ZAMANI: %d\n", gorev[i].bitis_zamani);
            }

            return;
        }
    }
    printf("Girilen ID'ye ait gorev bulunamadi!\n");
}


//secilen algoritmaya gore 0. zamandaki ilk atamalari yapiyoruz
static void baslat(int algo, int sanal, Gorev *g, int n, Teknisyen *t, int q, int *kuyruk, int *ks) {
    *ks = 0;
    if (algo == 1)      sjf_atama_yap(sanal, g, n, t);
    else if (algo == 2) p_atama_yap(sanal, g, n, t);
    else if (algo == 3) rr_ilk_atama(sanal, g, n, t, q, kuyruk, ks);
    else if (algo == 4) kendi_algoritmamiz_atama(sanal, g, n, t);
}

//zamani 1 birim ilerleten fonksiyon
static void adim(int algo, int *sanal, Gorev *g, int n, Teknisyen *t, int q, int *kuyruk, int *ks) {
    if (algo == 1)      shortest_job(sanal, g, n, t);
    else if (algo == 2) priority(sanal, g, n, t);
    else if (algo == 3) round_robin(sanal, g, n, t, q, kuyruk, ks);
    else if (algo == 4) kendi_algoritmamiz(sanal, g, n, t);
}

int main() {
    int sanal_zaman = 0;
    Teknisyen t[4]; //teknisyenlerin ilk deger atamalari yapiliyor
    for (int i = 0; i < 4; i++) {
        t[i].guncel_durum = 0;
        t[i].guncel_id = -1;
        t[i].gorev_kalan_sure = 0;
        t[i].top_calisma_sure = 0;
        t[i].kalan_quantum_sure = 0;
        t[i].geciste_kalan_sure = 0;
        strcpy(t[i].guncel_konum, "BOS");
    }

    char dosya_yolu[512];
    FILE *mdosya = NULL; //dosya yolunu isteyip acmaya calisiyoruz
    while (mdosya == NULL) {
        printf("Dosya yolu giriniz:\n");
        if (!fgets(dosya_yolu, sizeof(dosya_yolu), stdin)) return 1;
        dosya_yolu[strcspn(dosya_yolu, "\r\n")] = '\0';
        mdosya = fopen(dosya_yolu, "r");
        if (mdosya == NULL) printf("Dosya acilamadi! Tekrar deneyin.\n");
    }

    //once satir sayisini say sonra dinamik ayir
    char buffersatir[256];
    int gorev_say = 0;
    while (fgets(buffersatir, sizeof(buffersatir), mdosya)) { //satir sayisini hesapliyoruz ona gore yer acacagiz
        char *p = buffersatir;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n' || *p == '\0' || *p == '#' || *p == '\r')
            continue;
        gorev_say++;
    }

    if (gorev_say == 0) {
        printf("Dosyada okunacak gorev satiri yok.\n");
        fclose(mdosya);
        return 0;
    }

    rewind(mdosya);
    //dinamik bellek ayirma islemleri
    Gorev *gorev = malloc(gorev_say * sizeof(Gorev));
    int *rr_kuyruk = malloc((gorev_say + 1) * sizeof(int));
    if (gorev == NULL || rr_kuyruk == NULL) {
        printf("Bellek ayrilamadi!\n");
        fclose(mdosya);
        return 1;
    }
    gorev_say = gorevler(gorev, mdosya);
    fclose(mdosya);

    if (gorev_say == 0) {
        printf("Dosyada gecerli gorev bulunamadi.\n");
        free(gorev);
        free(rr_kuyruk);
        return 0;
    }

    int kuyruk_sayisi = 0;
    int quantum_suresi = 0;

    while (1) {
        int algoritmasecim; //algoritma secim menusu
        do {
            printf("\nAlgoritma seciniz \n 1-Shortest Job \n 2-Priority \n 3-Round Robin \n 4-Kendi Algoritmaniz \n");
            algoritmasecim = int_oku("Seciminiz: ");
            if (algoritmasecim < 1 || algoritmasecim > 4)
                printf("Gecersiz secim! 1 ile 4 arasinda bir sayi giriniz.\n");
        } while (algoritmasecim < 1 || algoritmasecim > 4);

        if (algoritmasecim == 3) { //round robin icin quantum soruyoruz
            do {
                quantum_suresi = int_oku("Round robin icin Quantum suresini giriniz: ");
                if (quantum_suresi < 1)
                    printf("Quantum en az 1 olmalidir!\n");
            } while (quantum_suresi < 1);
        }

        simulasyonu_sifirla(gorev, gorev_say, t, &sanal_zaman);
        baslat(algoritmasecim, sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);

        bool alt_menude_kal = true;
        while (alt_menude_kal) { //kullanici menu dongusu
            printf("\n[Sanal Zaman: %d] | [Algoritma: %s]", sanal_zaman, algo_adi(algoritmasecim));
            if (algoritmasecim == 3)
                printf(" | [Quantum Suresi: %d]", quantum_suresi);
            printf("\n");

            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.\n");
            int secim = int_oku("Seciminizi giriniz: ");

            switch (secim) { //menu yonlendirmeleri burda yapiliyor
                case 1:
                    alt_menude_kal = false;
                    break;
                case 2:
                    tum_gorevleri_listele(gorev, gorev_say);
                    break;
                case 3:
                    duruma_gore_list(gorev, gorev_say);
                    break;
                case 4:
                    id_sor_list(gorev, gorev_say);
                    break;
                case 5:
                    teknisyen_durumu_goster(t, sanal_zaman);
                    break;
                case 6:
                    adim(algoritmasecim, &sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);
                    printf("Zaman 1 birim ilerletildi. Guncel sanal zaman: %d\n", sanal_zaman);
                    break;
                case 7: {
                    int n = int_oku("Kac birim ilerletilsin (N): ");
                    if (n <= 0) {
                        printf("N pozitif bir tam sayi olmalidir!\n");
                        break;
                    }
                    for (int k = 0; k < n; k++)
                        adim(algoritmasecim, &sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);
                    printf("Zaman %d birim ilerletildi. Guncel sanal zaman: %d\n", n, sanal_zaman);
                    break;
                }
                case 8: { //hedef zamana gonderme
                    int hedef = int_oku("Gidilecek hedef zamani giriniz: ");
                    if (hedef < 0) {
                        printf("Hedef zaman sifir veya daha buyuk olmalidir!\n");
                        break;
                    }
                    if (hedef == sanal_zaman) {
                        printf("Sistem zaten Zaman %d aninda.\n", sanal_zaman);
                        break;
                    }
                    if (hedef < sanal_zaman) {//bastan hesapla
                        simulasyonu_sifirla(gorev, gorev_say, t, &sanal_zaman);
                        baslat(algoritmasecim, sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);
                        printf("Gecmis zamana donuluyor...\n");
                    }
                    while (sanal_zaman < hedef)
                        adim(algoritmasecim, &sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);
                    printf("Hedef zamana ulasildi. Guncel sanal zaman: %d\n", sanal_zaman);
                    break;
                }
                case 9: {
                    printf("---ISTATISTIKLER---\n");
                    int toplam_gorev = 0;
                    int henuz_gelmeyen = 0, bekleyen = 0, devam_eden = 0, tamamlanan = 0;
                    float toplam_bekleme_suresi = 0;
                    float toplam_sistemde_kalma_suresi = 0;

                    //istatistik hesaplamalari
                    for (int i = 0; i<gorev_say; i++) {
                        toplam_gorev++;
                        if (gorev[i].durum == HENUZ_GELMEDI) henuz_gelmeyen++;
                        else if (gorev[i].durum == BEKLIYOR) bekleyen++;
                        else if (gorev[i].durum == DEVAM_EDIYOR) devam_eden++;
                        else if (gorev[i].durum == TAMAMLANDI) {
                            tamamlanan++;
                            //bekleme ve sistemde kalma surelerini buluyoruz
                            float bekleme_suresi = gorev[i].bitis_zamani - gorev[i].GELIS_ZAMANI - gorev[i].SURE;
                            toplam_bekleme_suresi += bekleme_suresi;
                            float turnaround = gorev[i].bitis_zamani - gorev[i].GELIS_ZAMANI;
                            toplam_sistemde_kalma_suresi += turnaround;
                        }
                    }

                    printf("Toplam Gorev Sayisi  : %d\n", toplam_gorev);
                    printf("- Henuz Gelmeyen     : %d\n", henuz_gelmeyen);
                    printf("- Bekleyen           : %d\n", bekleyen);
                    printf("- Devam Eden         : %d\n", devam_eden);
                    printf("- Tamamlanan         : %d\n", tamamlanan);
                    printf("-----------------------------------------------\n");

                    if (tamamlanan == gorev_say) { //makespan, son bitis zamanini hesapla ve yazdir
                        int son_bitis = 0;
                        for (int i = 0; i < gorev_say; i++)
                            if (gorev[i].bitis_zamani > son_bitis) son_bitis = gorev[i].bitis_zamani;
                        printf("Son Bitis Zamani (Makespan): %d\n", son_bitis);
                    }

                    if (tamamlanan>0) { //ortalamalari hesaplama ve ekrana yazdirma
                        float ortalama_bekleme = toplam_bekleme_suresi / tamamlanan;
                        float ortalama_turnaround = toplam_sistemde_kalma_suresi / tamamlanan;
                        printf("Ortalama Bekleme Suresi    : %.3f\n", ortalama_bekleme);
                        printf("Ort. Sistemde Kalma Suresi : %.3f\n", ortalama_turnaround);
                    }
                    else {
                        printf("Ortalama Bekleme Suresi    : Hesaplanamaz\n");
                        printf("Ort. Sistemde Kalma Suresi : Hesaplanamaz\n");
                    }
                    printf("-----------------------------------------------\n");

                    if (sanal_zaman > 0 ) { //kullanim oranlarini cikariyoruz
                        float genel_toplam_calisma = 0;
                        for (int tek = 0; tek<4; tek++) {
                            genel_toplam_calisma += t[tek].top_calisma_sure;
                            float kullanim_orani = ((float)t[tek].top_calisma_sure/ sanal_zaman) * 100;
                            printf("T%d Kullanim Orani          : %% %.3f\n", tek + 1, kullanim_orani);
                        }
                        float genel_kullanim = (genel_toplam_calisma/ (4 * sanal_zaman)) * 100;
                        printf("\nGenel Kullanim Orani       : %% %.3f\n", genel_kullanim);
                    }
                    else {
                        printf("Teknisyen Kullanim Oranlari: Hesaplanamaz (Zaman = 0)\n");
                        printf("Genel Kullanim Orani       : Hesaplanamaz (Zaman = 0)\n");
                    }
                    printf("-----------------------------------------------\n");
                    break;
                }
                case 10:
                    simulasyonu_sifirla(gorev, gorev_say, t, &sanal_zaman);
                    baslat(algoritmasecim, sanal_zaman, gorev, gorev_say, t, quantum_suresi, rr_kuyruk, &kuyruk_sayisi);
                    printf("Simulasyon baslangic durumuna (Zaman = 0) sifirlandi.\n");
                    break;
                case 11: //rami bosaltip cikiyoruz
                    printf("Cikis yapiliyor...\n");
                    free(gorev);
                    free(rr_kuyruk);
                    return 0;
                default:
                    printf("Gecerli bir cevap giriniz!\n");
            }
        }
    }
    return 0;
}
