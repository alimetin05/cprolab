#include <stdio.h>

int main(){

    int algoritmasecim;
    printf("Algoritma seciniz \n 1-Shortest Job \n 2-Priority \n 3-Round Robin \n 4-Kendi Algoritmaniz \nSeciminiz: ");
    scanf("%d", &algoritmasecim);   

    switch(algoritmasecim){
        case 1:
            printf("1-Algoritma sec veya degistir.\n2-Tum gorevleri listele.\n3-Gorevleri durumuna gore listele.\n4-Gorev ID ile sorgula\n5-Teknisyenlerin durumunu goster.\n6-Zamani bir birim ilerlet.\n7-Zamani N birim ilerlet.\n8-Belirli bir zamana git.\n9-Istatistikleri goster.\n10-Simulasyonu sifirla.\n11-Cikis.");           
            
            break;
        case 2:

            break;
        case 3:

            break;
        case 4:

            break;
        default:
            printf("Gecerli bir cevap giriniz!");
    }

    return 0;
}
