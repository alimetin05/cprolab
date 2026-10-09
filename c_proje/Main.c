#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

struct teknisyen{
    int tek_durum;
    int guncel_id;
    int gorev_kalan_sure;
    int top_calisma_sure;
    int kalan_quantum_sure;
};

void shortest_job(int sanalzaman)
{

}

void priority(int sanalzaman)
{

}

void round_robin(int sanalzaman)
{

}

char *gorev_okuma()
{
    FILE *dosya = fopen("gorev.txt", "r");
    if (dosya == NULL) {
        printf("Dosya acilamadi!\n");
        return NULL;
    }
    fseek(dosya, 0, SEEK_END);
    long long dosya_boyutu = ftell(dosya);
    fseek(dosya, 0, SEEK_SET);

    char *icerik = (char *)malloc(dosya_boyutu + 1);
    if (icerik == NULL) {
        printf("Bellek tahsis edilemedi!\n");
        fclose(dosya);
        return NULL;
    }
    
    size_t okunan = fread(icerik, sizeof(char), dosya_boyutu, dosya);
    icerik[okunan] = '\0';
    fclose(dosya);

   return icerik;
}

int main()
{
    int sanal_zaman = 0;
    struct teknisyen t[4];

    int algoritmasecim;
    int secim;
    printf("Algoritma seciniz \n 1-Shortest Job \n 2-Priority \n 3-Round Robin \n 4-Kendi Algoritmaniz \nSeciminiz: ");
    scanf("%d", &algoritmasecim);   

    switch(algoritmasecim){
        case 1:
            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.");           
            scanf("%d", &secim);

            break;
        case 2:
            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.");           
            scanf("%d", &secim);
            break;
        case 3:
            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.");           
            scanf("%d", &secim);

            break;
        case 4:
            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.");           
            scanf("%d", &secim);

            break;
        default:
            printf("Gecerli bir cevap giriniz!");
    }

    return 0;
}