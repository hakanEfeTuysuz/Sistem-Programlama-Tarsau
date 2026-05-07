#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define MAX_FILES 32
#define MAX_SIZE (200 * 1024 * 1024)

// Dosyanin ASCII (metin) olup olmadigini kontrol eden fonksiyon
int is_ascii_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return -1;

    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (ch > 127 || ch == '\0') {
            fclose(file);
            return 0;
        }
    }
    fclose(file);
    return 1;
}

// Dosya boyutunu (byte) donduren fonksiyon
long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0) return st.st_size;
    return -1;
}

// Dosya izinlerini (ornegin 0644) octal formatta donduren fonksiyon
int get_file_permissions(const char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0) return st.st_mode & 0777;
    return -1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Hata: Eksik parametre girdiniz!\n");
        return 1;
    }

    // ==========================================
    //          ARSIVLEME MODU (-b)
    // ==========================================
    if (strcmp(argv[1], "-b") == 0) {
        char *output_file = "a.sau";
        char *input_files[MAX_FILES];
        int file_count = 0;
        long total_size = 0;

        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "-o") == 0) {
                if (i + 1 < argc) {
                    output_file = argv[i + 1];
                    i++;
                }
            } else {
                if (file_count >= MAX_FILES) {
                    printf("Hata: En fazla %d dosya girebilirsiniz.\n", MAX_FILES);
                    return 1;
                }
                input_files[file_count++] = argv[i];
            }
        }

        if (file_count == 0) {
            printf("Hata: Arsivlenecek hic girdi dosyasi belirtilmedi.\n");
            return 1;
        }

        for (int i = 0; i < file_count; i++) {
            long size = get_file_size(input_files[i]);
            if (size == -1) {
                printf("Hata: '%s' dosyasi bulunamadi!\n", input_files[i]);
                return 1;
            }
            
            int ascii_check = is_ascii_file(input_files[i]);
            if (ascii_check == 0) {
                printf("%s giris dosyasinin formati uyumsuzdur!\n", input_files[i]);
                return 1;
            } else if (ascii_check == -1) {
                printf("Hata: '%s' dosyasi okunamadi!\n", input_files[i]);
                return 1;
            }
            total_size += size;
        }

        if (total_size > MAX_SIZE) {
            printf("Hata: Giris dosyalarinin toplam boyutu 200 MB'i gecemez!\n");
            return 1;
        }

        FILE *out_file = fopen(output_file, "w");
        if (!out_file) {
            printf("Hata: Cikti dosyasi '%s' olusturulamadi!\n", output_file);
            return 1;
        }

        char metadata[8192] = "";
        char temp[256];

        for (int i = 0; i < file_count; i++) {
            long size = get_file_size(input_files[i]);
            int perms = get_file_permissions(input_files[i]);
            sprintf(temp, "%s,%04o,%ld|", input_files[i], perms, size);
            strcat(metadata, temp);
        }

        int org_size = 10 + strlen(metadata);
        fprintf(out_file, "%010d", org_size);
        fprintf(out_file, "%s", metadata);

        for (int i = 0; i < file_count; i++) {
            FILE *in_file = fopen(input_files[i], "r");
            if (in_file) {
                int ch;
                while ((ch = fgetc(in_file)) != EOF) {
                    fputc(ch, out_file);
                }
                fclose(in_file);
            }
        }

        fclose(out_file);
        printf("[BASARILI] Arsivleme tamamlandi! %s olusturuldu.\n", output_file);

    // ==========================================
    //           CIKARMA MODU (-a)
    // ==========================================
    } else if (strcmp(argv[1], "-a") == 0) {
        if (argc < 3) {
            printf("Hata: Cikarilacak .sau arsiv dosyasini belirtmelisiniz.\n");
            return 1;
        }
        
        char *archive_file = argv[2];
        char *target_dir = NULL;
        if (argc >= 4) {
            target_dir = argv[3];
        }

        // 1. Dosya uzantisi ".sau" mu kontrol et
        int len = strlen(archive_file);
        if (len < 4 || strcmp(archive_file + len - 4, ".sau") != 0) {
            printf("Arşiv dosyası uygunsuz veya bozuk!\n");
            return 1;
        }

        // 2. Arsiv dosyasini ac
        FILE *arc = fopen(archive_file, "r");
        if (!arc) {
            printf("Hata: Arsiv dosyasi acilamadi!\n");
            return 1;
        }

        // 3. Eger hedef dizin verildiyse ve yoksa, olustur
        if (target_dir != NULL) {
            struct stat st = {0};
            if (stat(target_dir, &st) == -1) {
                mkdir(target_dir, 0700); // Dizini okuma, yazma, giris izinleriyle yarat
            }
        }

        // 4. Ilk 10 bayti okuyup organizasyon boyutunu bul
        char org_size_str[11];
        if (fread(org_size_str, 1, 10, arc) != 10) {
            printf("Arşiv dosyası uygunsuz veya bozuk!\n");
            fclose(arc);
            return 1;
        }
        org_size_str[10] = '\0';
        long org_size = atol(org_size_str);

        // 5. Metadata kismini okuyup hafizaya al
        long meta_len = org_size - 10;
        if (meta_len <= 0) {
            printf("Arşiv dosyası uygunsuz veya bozuk!\n");
            fclose(arc);
            return 1;
        }

        char *metadata = malloc(meta_len + 1);
        if (!metadata) {
            printf("Hata: Bellek tahsisi basarisiz!\n");
            fclose(arc);
            return 1;
        }

        // fread'in donus degerini kontrol ederek uyaridan kurtuluyoruz
        if (fread(metadata, 1, meta_len, arc) != (size_t)meta_len) {
            printf("Hata: Arsivden metadata tam okunamadi!\n");
            free(metadata);
            fclose(arc);
            return 1;
        }
        metadata[meta_len] = '\0';

        // 6. Metadata'yi parcala (Tokenize) ve dosyalari cikar
        char *record = strtok(metadata, "|");
        while (record != NULL) {
            char filename[256];
            int perms;
            long size;
            
            // "Dosya adi,izinler,boyut" seklinde oku (%o ile octal izin, %ld ile boyut)
            if (sscanf(record, "%[^,],%o,%ld", filename, &perms, &size) == 3) {
                char out_path[512];
                if (target_dir) {
                    sprintf(out_path, "%s/%s", target_dir, filename);
                } else {
                    strcpy(out_path, filename);
                }

                // Cikarilan dosyayi diske yaz
                FILE *out = fopen(out_path, "w");
                if (out) {
                    // Tam olarak 'size' kadar byte'i kopyala
                    for (long i = 0; i < size; i++) {
                        fputc(fgetc(arc), out);
                    }
                    fclose(out);
                    
                    // Orijinal izinleri uygula (chmod)
                    chmod(out_path, perms);
                }
            }
            // Bir sonraki dosyaya gec
            record = strtok(NULL, "|");
        }

        free(metadata);
        fclose(arc);
        printf("[BASARILI] Arsiv basariyla cikarildi!\n");

    } else {
        printf("Hata: Gecersiz parametre! Lutfen '-b' veya '-a' kullanin.\n");
        return 1;
    }

    return 0;
}