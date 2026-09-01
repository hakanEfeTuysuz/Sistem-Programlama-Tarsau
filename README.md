# Tarsau

Tarsau, C programlama dili ile yazılmış basit bir komut satırı arşivleme aracıdır. Temel olarak birden fazla ASCII (metin) dosyasını tek bir `.sau` uzantılı dosyada birleştirmek ve daha sonra bu dosyaları orijinal erişim izinleriyle geri çıkarmak için tasarlanmıştır.

Herhangi bir sıkıştırma (compression) işlemi yapmaz, sadece dosyaları ardışık olarak tek bir dosyada paketler.

## Özellikler ve Kapasite Sınırları
- **Sadece Metin Dosyaları:** Araç, yalnızca ASCII formatındaki dosyaları destekler. İkili (binary) dosyalar (resim, çalıştırılabilir dosyalar vs.) arşivlenemez.
- **Kapasite:** Tek bir işlemde en fazla 32 dosya arşivlenebilir. Girdi dosyalarının toplam boyutu 200 MB'ı aşamaz.
- **İzinleri Koruma:** Arşivlenen dosyaların temel izinleri (örn. 0644) metadataya kaydedilir ve arşivden çıkarma sırasında `chmod` ile geri yüklenir.
- **Uzantı:** Çıkarma işlemi yalnızca `.sau` uzantılı arşiv dosyaları üzerinde yapılabilir.

## Derleme

Projeyi derlemek için standart bir C derleyicisi (`gcc`) kullanabilirsiniz:

```bash
gcc tarsau.c -o tarsau
```

## Kullanım Seçenekleri

### 1. Arşivleme Modu (-b)
Birden fazla metin dosyasını paketlemek için `-b` parametresi kullanılır. Çıktı dosyasının adını `-o` parametresi ile belirleyebilirsiniz. Eğer `-o` kullanılmazsa, arşiv `a.sau` adıyla oluşturulur.

```bash
# Temel arşivleme (Çıktı: a.sau)
./tarsau -b dosya1.txt dosya2.txt

# Çıktı dosyasının ismini belirleyerek arşivleme
./tarsau -b dosya1.txt dosya2.txt -o arsiv.sau
```

### 2. Çıkarma Modu (-a)
Mevcut bir `.sau` arşivini açmak için `-a` parametresi kullanılır. Dosyaların belirli bir klasöre çıkarılmasını isterseniz, klasör yolunu argüman olarak ekleyebilirsiniz (klasör yoksa oluşturulur).

```bash
# Dosyaları bulunulan dizine çıkarma
./tarsau -a arsiv.sau

# Dosyaları belirli bir hedef dizine çıkarma
./tarsau -a arsiv.sau ./cikarilan_dosyalar
```

## Sınırlamalar ve Gerçekler
- Bu proje basit bir prototiptir. Karmaşık dizin ağaçlarını (klasör içindeki klasörleri vb.) arşivlemez; sadece kendisine parametre olarak verilen dosyaları işler.
- Sıkıştırma yapmadığı için depolama alanından tasarruf sağlamaz, sadece dosyaları tek parça haline getirir.
- Güvenlik ve performans optimizasyonları içermediği için kritik verilerde veya büyük ölçekli sistemlerde kullanılması önerilmez.
