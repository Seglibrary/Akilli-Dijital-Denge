#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <clocale>
#include <chrono>
#include <ctime>
#include <thread>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

using namespace std;

// Uygulama kullanım verisini SANİYE cinsinden tutan yapı
struct UygulamaVerisi {
    string uygulamaAdi;
    long long toplamSureSaniye; 
};

// Arka planda aynı anda çalışan birden fazla uygulamayı takip eden yapı
struct AktifOturum {
    string uygulamaAdi;
    chrono::steady_clock::time_point baslangicZamani;
};

class EkranSuresiYoneticisi {
private:
    // Tarih bazlı veri yapısı
    map<string, vector<UygulamaVerisi>> gunlukKayitlar;
    
    // Aynı anda açık olan uygulamaların listesi
    vector<AktifOturum> aktifOturumlar;

    // Dinamik popüler uygulama listesi
    vector<string> populerUygulamalar = {
        "Instagram",
        "YouTube",
        "WhatsApp",
        "TikTok",
        "Netflix",
        "X (Twitter)"
    };

    // Bilimsel Limitler (Hesaplamaların doğruluğu için Saniye cinsinden)
    const long long LIMIT_GUNLUK_SN = 120 * 60;     // 2 Saat
    const long long LIMIT_HAFTALIK_SN = 840 * 60;   // 14 Saat
    const long long LIMIT_AYLIK_SN = 3600 * 60;     // 60 Saat
    const string RAPOR_SABLONU = "rapor_template.html";
    const string RAPOR_DOSYASI = "rapor.html";
    const string STIL_DOSYASI = "style.css";

    string mevcutTarihiAl() {
        auto simdi = chrono::system_clock::now();
        time_t simdi_time = chrono::system_clock::to_time_t(simdi);
        tm ltm;
        
        #ifdef _WIN32
        localtime_s(&ltm, &simdi_time);
        #else
        localtime_r(&simdi_time, &ltm);
        #endif

        char tampon[11];
        strftime(tampon, sizeof(tampon), "%Y-%m-%d", &ltm);
        return string(tampon);
    }

    string mevcutAyiAl() {
        return mevcutTarihiAl().substr(0, 7);
    }

    // Toplam saniyeyi anlaşılır Saat, Dakika, Saniye formatına dönüştüren yardımcı fonksiyon
    void sureyiYazdir(long long toplamSaniye) {
        int saat = toplamSaniye / 3600;
        int dakika = (toplamSaniye % 3600) / 60;
        int saniye = toplamSaniye % 60;

        if (saat > 0) cout << saat << " saat ";
        if (dakika > 0 || saat > 0) cout << dakika << " dk ";
        cout << saniye << " sn";
    }

    string sureyiMetneDonustur(long long toplamSaniye) {
        int saat = toplamSaniye / 3600;
        int dakika = (toplamSaniye % 3600) / 60;
        int saniye = toplamSaniye % 60;
        ostringstream sonuc;

        if (saat > 0) sonuc << saat << " saat ";
        if (dakika > 0 || saat > 0) sonuc << dakika << " dk ";
        sonuc << saniye << " sn";
        return sonuc.str();
    }

    string htmlKacis(const string& metin) {
        string sonuc;
        for (char karakter : metin) {
            switch (karakter) {
                case '&': sonuc += "&amp;"; break;
                case '<': sonuc += "&lt;"; break;
                case '>': sonuc += "&gt;"; break;
                case '"': sonuc += "&quot;"; break;
                default: sonuc += karakter; break;
            }
        }
        return sonuc;
    }

    string dosyaOku(const string& dosyaAdi) {
        ifstream dosya(dosyaAdi);
        if (!dosya.is_open()) {
            return "";
        }

        ostringstream icerik;
        icerik << dosya.rdbuf();
        return icerik.str();
    }

    void metinDegistir(string& kaynak, const string& aranan, const string& yeniMetin) {
        size_t konum = 0;
        while ((konum = kaynak.find(aranan, konum)) != string::npos) {
            kaynak.replace(konum, aranan.length(), yeniMetin);
            konum += yeniMetin.length();
        }
    }

    vector<UygulamaVerisi> siraliGunlukKayitlariAl(const string& tarih) {
        vector<UygulamaVerisi> siraliKayitlar = gunlukKayitlar[tarih];
        sort(siraliKayitlar.begin(), siraliKayitlar.end(), [](const UygulamaVerisi& a, const UygulamaVerisi& b) {
            return a.toplamSureSaniye > b.toplamSureSaniye;
        });
        return siraliKayitlar;
    }

    void gunlukRaporHtmlOlustur(const string& bugun, long long toplam, const vector<UygulamaVerisi>& siraliKayitlar) {
        string sablon = dosyaOku(RAPOR_SABLONU);
        if (sablon.empty()) {
            cout << "[UYARI] Gunluk rapor sablonu okunamadi.\n";
            return;
        }

        long long enYuksekSure = siraliKayitlar.empty() ? 1 : siraliKayitlar.front().toplamSureSaniye;
        if (enYuksekSure <= 0) enYuksekSure = 1;

        ostringstream grafikSatirlari;
        ostringstream tabloSatirlari;

        for (const auto& kayit : siraliKayitlar) {
            double oran = static_cast<double>(kayit.toplamSureSaniye) / static_cast<double>(enYuksekSure);
            int genislik = static_cast<int>(oran * 100.0);
            if (genislik < 4) genislik = 4;

            grafikSatirlari << "<div class=\"grafik-satiri\">\n";
            grafikSatirlari << "<div class=\"grafik-etiket\">" << htmlKacis(kayit.uygulamaAdi) << "</div>\n";
            grafikSatirlari << "<div class=\"grafik-cubuk-zemin\"><div class=\"grafik-cubuk\" style=\"width:" << genislik << "%\"></div></div>\n";
            grafikSatirlari << "<div class=\"grafik-deger\">" << htmlKacis(sureyiMetneDonustur(kayit.toplamSureSaniye)) << "</div>\n";
            grafikSatirlari << "</div>\n";
        }

        for (size_t i = 0; i < siraliKayitlar.size(); ++i) {
            double pay = toplam > 0 ? (static_cast<double>(siraliKayitlar[i].toplamSureSaniye) * 100.0 / static_cast<double>(toplam)) : 0.0;
            tabloSatirlari << "<tr>";
            tabloSatirlari << "<td>" << i + 1 << "</td>";
            tabloSatirlari << "<td>" << htmlKacis(siraliKayitlar[i].uygulamaAdi) << "</td>";
            tabloSatirlari << "<td>" << htmlKacis(sureyiMetneDonustur(siraliKayitlar[i].toplamSureSaniye)) << "</td>";
            tabloSatirlari << "<td>" << fixed << setprecision(1) << pay << "%</td>";
            tabloSatirlari << "</tr>\n";
        }

        metinDegistir(sablon, "{{STIL_DOSYASI}}", STIL_DOSYASI);
        metinDegistir(sablon, "{{TARIH}}", htmlKacis(bugun));
        metinDegistir(sablon, "{{TOPLAM_SURE}}", htmlKacis(sureyiMetneDonustur(toplam)));
        metinDegistir(sablon, "{{UYGULAMA_SAYISI}}", to_string(siraliKayitlar.size()));
        metinDegistir(sablon, "{{GUNLUK_LIMIT}}", htmlKacis(sureyiMetneDonustur(LIMIT_GUNLUK_SN)));
        metinDegistir(sablon, "{{ACIKLAMA}}", "Uygulamalar kullanim suresine gore buyukten kucuge siralandi.");
        metinDegistir(sablon, "{{BASLIK}}", "Gunluk Kullanim Ozeti");
        metinDegistir(sablon, "{{OZET_SINIFI}}", "ozet-kartlari");
        metinDegistir(sablon, "{{GUNLUK_KARTI}}", "<div class=\"kart\"><span>Uygulama Sayisi</span><strong>" + to_string(siraliKayitlar.size()) + "</strong></div>\n            <div class=\"kart\"><span>Gunluk Limit</span><strong>" + htmlKacis(sureyiMetneDonustur(LIMIT_GUNLUK_SN)) + "</strong></div>");
        metinDegistir(sablon, "{{SOL_BOLUM}}", "<section class=\"panel grafik-panel\">\n                <h2>Karsilastirma Grafigi</h2>\n                <div class=\"grafik-alani\">\n" + grafikSatirlari.str() + "                </div>\n            </section>");
        metinDegistir(sablon, "{{SAG_BOLUM}}", "<section class=\"panel tablo-panel\">\n                <h2>Sirali Tablo</h2>\n                <table>\n                    <thead>\n                        <tr>\n                            <th>Sira</th>\n                            <th>Uygulama</th>\n                            <th>Kullanim Suresi</th>\n                            <th>Pay</th>\n                        </tr>\n                    </thead>\n                    <tbody>\n" + tabloSatirlari.str() + "                    </tbody>\n                </table>\n            </section>");
        metinDegistir(sablon, "{{GRAFIK_SATIRLARI}}", grafikSatirlari.str());
        metinDegistir(sablon, "{{TABLO_SATIRLARI}}", tabloSatirlari.str());
        metinDegistir(sablon, "{{DILIMLER}}", "");
        metinDegistir(sablon, "{{ACIKLAMA_SATIRLARI}}", "");

        ofstream dosya(RAPOR_DOSYASI);
        if (!dosya.is_open()) {
            cout << "[UYARI] Web raporu dosyasi olusturulamadi.\n";
            return;
        }

        dosya << sablon;
    }

    void pastaRaporHtmlOlustur(const string& bugun, long long toplam, const vector<UygulamaVerisi>& siraliKayitlar) {
        string sablon = dosyaOku(RAPOR_SABLONU);
        if (sablon.empty()) {
            cout << "[UYARI] Pasta grafik sablonu okunamadi.\n";
            return;
        }

        vector<string> renkler = {
            "#38bdf8",
            "#22c55e",
            "#f59e0b",
            "#f97316",
            "#a78bfa",
            "#ef4444",
            "#14b8a6",
            "#eab308"
        };

        ostringstream dilimStili;
        ostringstream aciklamaSatirlari;
        double baslangic = 0.0;
        long long limitIciToplam = min(toplam, LIMIT_GUNLUK_SN);
        long long kalanSure = toplam < LIMIT_GUNLUK_SN ? LIMIT_GUNLUK_SN - toplam : 0;
        long long asilanSure = toplam > LIMIT_GUNLUK_SN ? toplam - LIMIT_GUNLUK_SN : 0;
        long long limitteKullanilan = 0;

        if (siraliKayitlar.empty() || toplam <= 0) {
            dilimStili << "#475569 0% 100%";
            aciklamaSatirlari << "<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:#475569\"></span><div><strong>Veri yok</strong><p>Bugun kayit bulunmuyor.</p></div></div>\n";
        } else {
            for (size_t i = 0; i < siraliKayitlar.size(); ++i) {
                string renk = renkler[i % renkler.size()];
                long long limitIciSure = 0;

                if (limitteKullanilan < LIMIT_GUNLUK_SN) {
                    limitIciSure = min(siraliKayitlar[i].toplamSureSaniye, LIMIT_GUNLUK_SN - limitteKullanilan);
                    limitteKullanilan += limitIciSure;
                }

                if (limitIciSure > 0) {
                    double pay = static_cast<double>(limitIciSure) * 100.0 / static_cast<double>(LIMIT_GUNLUK_SN);
                    double bitis = baslangic + pay;

                    if (i > 0) {
                        dilimStili << ", ";
                    }

                    dilimStili << renk << " " << fixed << setprecision(1) << baslangic << "% " << bitis << "%";
                    baslangic = bitis;
                }

                double gercekPay = static_cast<double>(siraliKayitlar[i].toplamSureSaniye) * 100.0 / static_cast<double>(LIMIT_GUNLUK_SN);
                aciklamaSatirlari << "<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:" << renk << "\"></span><div><strong>"
                                  << htmlKacis(siraliKayitlar[i].uygulamaAdi) << "</strong><p>"
                                  << htmlKacis(sureyiMetneDonustur(siraliKayitlar[i].toplamSureSaniye)) << " - "
                                  << fixed << setprecision(1) << gercekPay << "% gunluk limit</p></div></div>\n";
            }

            if (kalanSure > 0) {
                if (!dilimStili.str().empty()) {
                    dilimStili << ", ";
                }

                dilimStili << "#dbe4ee " << fixed << setprecision(1) << baslangic << "% 100%";
                aciklamaSatirlari << "<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:#dbe4ee\"></span><div><strong>Kalan hak</strong><p>"
                                  << htmlKacis(sureyiMetneDonustur(kalanSure)) << " - "
                                  << fixed << setprecision(1) << (static_cast<double>(kalanSure) * 100.0 / static_cast<double>(LIMIT_GUNLUK_SN))
                                  << "% gunluk limit</p></div></div>\n";
            }

            if (asilanSure > 0) {
                aciklamaSatirlari << "<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:#ef4444\"></span><div><strong>Limit ustu kullanim</strong><p>"
                                  << htmlKacis(sureyiMetneDonustur(asilanSure)) << " - limit asinmis durumda</p></div></div>\n";
            }
        }

        metinDegistir(sablon, "{{STIL_DOSYASI}}", STIL_DOSYASI);
        metinDegistir(sablon, "{{TARIH}}", htmlKacis(bugun));
        metinDegistir(sablon, "{{TOPLAM_SURE}}", htmlKacis(sureyiMetneDonustur(toplam)));
        metinDegistir(sablon, "{{ACIKLAMA}}", "Daire, gunluk ekran suresi limitinin tamamini temsil eder. Uygulamalar limit icindeki paylariyla, kalan sure ise ayri bir dilim olarak gosterilir.");
        metinDegistir(sablon, "{{BASLIK}}", "Pasta Grafik Ozeti");
        metinDegistir(sablon, "{{OZET_SINIFI}}", "ozet-kartlari");
        metinDegistir(sablon, "{{GUNLUK_KARTI}}", "<div class=\"kart\"><span>Gunluk Limit</span><strong>" + htmlKacis(sureyiMetneDonustur(LIMIT_GUNLUK_SN)) + "</strong></div>\n            <div class=\"kart\"><span>Kalan Hak</span><strong>" + htmlKacis(sureyiMetneDonustur(kalanSure)) + "</strong></div>");
        metinDegistir(sablon, "{{SOL_BOLUM}}", "<section class=\"panel pasta-panel\">\n                <div class=\"pasta-grafik\" style=\"background: conic-gradient(" + dilimStili.str() + ");\"></div>\n            </section>");
        metinDegistir(sablon, "{{SAG_BOLUM}}", "<section class=\"panel legend-panel\">\n                <h2>Dagilim Detayi</h2>\n                <div class=\"legend-list\">\n" + aciklamaSatirlari.str() + "                </div>\n            </section>");
        metinDegistir(sablon, "{{DILIMLER}}", dilimStili.str());
        metinDegistir(sablon, "{{ACIKLAMA_SATIRLARI}}", aciklamaSatirlari.str());
        metinDegistir(sablon, "{{UYGULAMA_SAYISI}}", "");
        metinDegistir(sablon, "{{GUNLUK_LIMIT}}", "");
        metinDegistir(sablon, "{{GRAFIK_SATIRLARI}}", "");
        metinDegistir(sablon, "{{TABLO_SATIRLARI}}", "");

        ofstream dosya(RAPOR_DOSYASI);
        if (!dosya.is_open()) {
            cout << "[UYARI] Pasta grafik dosyasi olusturulamadi.\n";
            return;
        }

        dosya << sablon;
    }

    void raporuAc(const string& dosyaAdi) {
        #ifdef _WIN32
        ShellExecuteA(NULL, "open", dosyaAdi.c_str(), NULL, NULL, SW_SHOWNORMAL);
        #else
        system(("xdg-open " + dosyaAdi).c_str());
        #endif
    }

public:
    void verileriYukle() {
        ifstream dosya("ekran_suresi_veri.txt");
        if (dosya.is_open()) {
            gunlukKayitlar.clear();
            string satir;
            while (getline(dosya, satir)) {
                size_t pos1 = satir.find(',');
                size_t pos2 = satir.find(',', pos1 + 1);
                if (pos1 != string::npos && pos2 != string::npos) {
                    string tarih = satir.substr(0, pos1);
                    string uygulama = satir.substr(pos1 + 1, pos2 - pos1 - 1);
                    long long sure = stoll(satir.substr(pos2 + 1));
                    gunlukKayitlar[tarih].push_back({ uygulama, sure });
                }
            }
            dosya.close();
        }
    }

    void verileriKaydet() {
        ofstream dosya("ekran_suresi_veri.txt");
        if (dosya.is_open()) {
            for (const auto& gun : gunlukKayitlar) {
                for (const auto& kayit : gun.second) {
                    dosya << gun.first << "," << kayit.uygulamaAdi << "," << kayit.toplamSureSaniye << "\n";
                }
            }
            dosya.close();
        }
    }

    void populerUygulamalariListele() {
        cout << "\n--- Takip Edilebilir Uygulamalar ---\n";
        for (size_t i = 0; i < populerUygulamalar.size(); ++i) {
            cout << i + 1 << ". " << populerUygulamalar[i] << "\n";
        }
        cout << populerUygulamalar.size() + 1 << ". Diğer (Yeni Uygulama Ekle)\n";
    }

    // Seçilen uygulamayı kilitlenmeden arka planda başlatan fonksiyon
    void uygulamaOturumuBaslat(int secim) {
        string uygulamaAdi = "";
        cin.ignore(10000, '\n');

        if (secim == (int)populerUygulamalar.size() + 1) {
            cout << "Eklemek istediğiniz yeni uygulamanın adını girin: ";
            getline(cin, uygulamaAdi);
            populerUygulamalar.push_back(uygulamaAdi);
            cout << "[" << uygulamaAdi << "] başarıyla sisteme tanımlandı.\n";
        }
        else if (secim >= 1 && secim <= (int)populerUygulamalar.size()) {
            uygulamaAdi = populerUygulamalar[secim - 1];
        }
        else {
            cout << "Geçersiz seçim yaptınız.\n";
            return;
        }

        // Uygulama zaten açıksa uyarı ver (Çift sayacı engeller)
        for (const auto& ot : aktifOturumlar) {
            if (ot.uygulamaAdi == uygulamaAdi) {
                cout << "[UYARI] " << uygulamaAdi << " zaten arka planda çalışıyor!\n";
                return;
            }
        }

        // Kronometreyi arka planda listeye atıp başlat
        AktifOturum yeniOturum = { uygulamaAdi, chrono::steady_clock::now() };
        aktifOturumlar.push_back(yeniOturum);

        cout << "\n[BAŞLADI] " << uygulamaAdi << " arka planda kullanılıyor...\n";
        cout << "Şu an ana menüdesiniz. İsterseniz başka bir sekme/uygulama daha açabilirsiniz.\n";
    }

    // Açık olan tüm programları gösteren ve süresini kaydetmek için durdurma sağlayan menü
    void aktifOturumlariYonet() {
        if (aktifOturumlar.empty()) {
            cout << "\nŞu anda arka planda çalışan veya açık olan bir sekme/uygulama yok.\n";
            return;
        }

        cout << "\n================ AKTİF ÇALIŞAN UYGULAMALAR ================\n";
        auto simdi = chrono::steady_clock::now();
        for (size_t i = 0; i < aktifOturumlar.size(); ++i) {
            auto gecenSn = chrono::duration_cast<chrono::seconds>(simdi - aktifOturumlar[i].baslangicZamani).count();
            cout << i + 1 << ". " << left << setw(18) << aktifOturumlar[i].uygulamaAdi << " (Mevcut Süre: ";
            sureyiYazdir(gecenSn);
            cout << ")\n";
        }
        cout << aktifOturumlar.size() + 1 << ". Hiçbirini kapatma (Ana Menüye Dön)\n";
        cout << "\nKapatmak ve kaydetmek istediğiniz programın numarasını seçin: ";
        
        int secim;
        cin >> secim;

        if (cin.fail() || secim < 1 || secim > (int)aktifOturumlar.size() + 1) {
            cout << "Geçersiz seçim yapıldı.\n";
            cin.clear();
            cin.ignore(10000, '\n');
            return;
        }

        if (secim == (int)aktifOturumlar.size() + 1) return; // Menüye dön

        // Seçilen oturumu kapat, süresini hesapla ve kaydet
        int indeks = secim - 1;
        auto bitisZamani = chrono::steady_clock::now();
        long long gecenSaniye = chrono::duration_cast<chrono::seconds>(bitisZamani - aktifOturumlar[indeks].baslangicZamani).count();
        string kapatilanUygulama = aktifOturumlar[indeks].uygulamaAdi;
        string bugun = mevcutTarihiAl();

        bool uygulamaBulundu = false;
        for (auto& kayit : gunlukKayitlar[bugun]) {
            if (kayit.uygulamaAdi == kapatilanUygulama) {
                kayit.toplamSureSaniye += gecenSaniye;
                uygulamaBulundu = true;
                break;
            }
        }

        if (!uygulamaBulundu) {
            gunlukKayitlar[bugun].push_back({ kapatilanUygulama, gecenSaniye });
        }

        verileriKaydet(); // Anlık olarak dosyaya güvenle yaz

        cout << "\n[SAYAÇ DURDURULDU] " << kapatilanUygulama << " oturumu sonlandırıldı.\n";
        cout << "Bu oturumda eklenen net süre: ";
        sureyiYazdir(gecenSaniye);
        cout << "\n";

        // Aktifler listesinden kaldır
        aktifOturumlar.erase(aktifOturumlar.begin() + indeks);

        // Limit Aşım Kontrolü
        long long gunlukToplam = gunlukToplamSure(bugun);
        if (gunlukToplam > LIMIT_GUNLUK_SN) {
            cout << "\n======================================================\n";
            cout << "[UYARI] BİLİMSEL GÜNLÜK EKRAN SÜRESİ LİMİTİNİ AŞTINIZ!\n";
            cout << "Bugünkü Toplam Süreniz: "; sureyiYazdir(gunlukToplam); cout << "\n";
            cout << "Sınırı aşan süre: "; sureyiYazdir(gunlukToplam - LIMIT_GUNLUK_SN); cout << "\n";
            cout << "======================================================\n";
        }
    }

    long long gunlukToplamSure(const string& tarih) {
        long long toplam = 0;
        if (gunlukKayitlar.find(tarih) != gunlukKayitlar.end()) {
            for (const auto& kayit : gunlukKayitlar[tarih]) {
                toplam += kayit.toplamSureSaniye;
            }
        }
        return toplam;
    }

    void gunlukRapor() {
        string bugun = mevcutTarihiAl();
        cout << "\n================ GÜNLÜK RAPOR (" << bugun << ") ================\n";
        
        if (gunlukKayitlar.find(bugun) == gunlukKayitlar.end() || gunlukKayitlar[bugun].empty()) {
            cout << "Bugüne ait henüz bir kullanım kaydı bulunmuyor.\n";
            return;
        }

        long long toplam = gunlukToplamSure(bugun);
        vector<UygulamaVerisi> siraliKayitlar = siraliGunlukKayitlariAl(bugun);

        for (const auto& kayit : gunlukKayitlar[bugun]) {
            cout << "- " << left << setw(18) << kayit.uygulamaAdi << ": ";
            sureyiYazdir(kayit.toplamSureSaniye); cout << "\n";
        }
        
        cout << "------------------------------------------------------\n";
        cout << "Toplam Ekran Süresi: "; sureyiYazdir(toplam); cout << "\n";
        
        if (toplam > LIMIT_GUNLUK_SN) {
            cout << "[DİKKAT] Bugün bilimsel sınırı "; sureyiYazdir(toplam - LIMIT_GUNLUK_SN); cout << " aştınız!\n";
        } else {
            cout << "[TEBRİKLER] Limit altındasınız. Kalan hakkınız: "; sureyiYazdir(LIMIT_GUNLUK_SN - toplam); cout << "\n";
        }
        cout << "======================================================\n";

        gunlukRaporHtmlOlustur(bugun, toplam, siraliKayitlar);
        raporuAc(RAPOR_DOSYASI);
    }

    void pastaGrafikRaporu() {
        string bugun = mevcutTarihiAl();
        cout << "\n================ PASTA GRAFIK RAPORU (" << bugun << ") ================\n";

        if (gunlukKayitlar.find(bugun) == gunlukKayitlar.end() || gunlukKayitlar[bugun].empty()) {
            cout << "Bugune ait pasta grafik olusturacak veri bulunmuyor.\n";
            return;
        }

        long long toplam = gunlukToplamSure(bugun);
        vector<UygulamaVerisi> siraliKayitlar = siraliGunlukKayitlariAl(bugun);

        pastaRaporHtmlOlustur(bugun, toplam, siraliKayitlar);
        raporuAc(RAPOR_DOSYASI);
    }

    void haftalikRapor() {
        cout << "\n================ SON 7 GÜNLÜK RAPOR ================\n";
        long long haftalikToplam = 0;
        bool veriBulundu = false;
        auto simdi = chrono::system_clock::now();

        for (int i = 0; i < 7; ++i) {
            auto gunZamani = simdi - chrono::hours(24 * i);
            time_t gun_time = chrono::system_clock::to_time_t(gunZamani);
            tm ltm;
            #ifdef _WIN32
            localtime_s(&ltm, &gun_time);
            #else
            localtime_r(&gun_time, &ltm);
            #endif
            char tampon[11];
            strftime(tampon, sizeof(tampon), "%Y-%m-%d", &ltm);
            string tarihStr(tampon);

            long long gunlukSure = gunlukToplamSure(tarihStr);
            if (gunlukSure > 0) {
                cout << "-> " << tarihStr << " : "; sureyiYazdir(gunlukSure); cout << "\n";
                haftalikToplam += gunlukSure;
                veriBulundu = true;
            }
        }

        if (!veriBulundu) {
            cout << "Son 7 güne ait herhangi bir veri kaydı bulunamadı.\n";
            return;
        }

        cout << "------------------------------------------------------\n";
        cout << "Bu Haftaki Toplam Ekran Süresi: "; sureyiYazdir(haftalikToplam); cout << "\n";
        cout << "Haftalık Bilimsel Sınır       : "; sureyiYazdir(LIMIT_HAFTALIK_SN); cout << "\n";
        cout << "------------------------------------------------------\n";

        if (haftalikToplam > LIMIT_HAFTALIK_SN) {
            cout << "[TEHLİKE] Haftalık bilimsel limiti "; sureyiYazdir(haftalikToplam - LIMIT_HAFTALIK_SN); cout << " aştınız!\n";
        } else {
            cout << "[BAŞARILI] Limit dahilindesiniz. Kalan süreniz: "; sureyiYazdir(LIMIT_HAFTALIK_SN - haftalikToplam); cout << "\n";
        }
        cout << "======================================================\n";
    }

    void aylikRapor() {
        string buAy = mevcutAyiAl();
        cout << "\n================ AYLIK RAPOR (" << buAy << ") ================\n";
        long long aylikToplam = 0;
        bool veriBulundu = false;

        for (const auto& gun : gunlukKayitlar) {
            if (gun.first.substr(0, 7) == buAy) {
                veriBulundu = true;
                aylikToplam += gunlukToplamSure(gun.first);
            }
        }

        if (!veriBulundu) {
            cout << "Bu aya ait herhangi bir veri kaydı bulunamadı.\n";
            return;
        }

        cout << "Aylık Toplam Ekran Süresi: "; sureyiYazdir(aylikToplam); cout << "\n";
        cout << "Aylık Bilimsel Limit     : "; sureyiYazdir(LIMIT_AYLIK_SN); cout << "\n";
        cout << "------------------------------------------------------\n";

        if (aylikToplam > LIMIT_AYLIK_SN) {
            cout << "[KRİTİK] Aylık ekran süresi limitini "; sureyiYazdir(aylikToplam - LIMIT_AYLIK_SN); cout << " aştınız!\n";
        } else {
            cout << "[SAĞLIKLI] Aylık süreç dengeli. Kalan kullanım: "; sureyiYazdir(LIMIT_AYLIK_SN - aylikToplam); cout << "\n";
        }
        cout << "======================================================\n";
    }

    // Program kapanırken, arka planda açık unutulan uygulamaları otomatik durdurup kaydeder
    void acikOturumlariOtomatikKapat() {
        if (aktifOturumlar.empty()) return;

        auto bitisZamani = chrono::steady_clock::now();
        string bugun = mevcutTarihiAl();

        cout << "\n[BİLGİ] Arka planda açık kalan sekmeler/uygulamalar otomatik kaydediliyor...\n";
        for (const auto& ot : aktifOturumlar) {
            long long gecenSaniye = chrono::duration_cast<chrono::seconds>(bitisZamani - ot.baslangicZamani).count();
            
            bool uygulamaBulundu = false;
            for (auto& kayit : gunlukKayitlar[bugun]) {
                if (kayit.uygulamaAdi == ot.uygulamaAdi) {
                    kayit.toplamSureSaniye += gecenSaniye;
                    uygulamaBulundu = true;
                    break;
                }
            }
            if (!uygulamaBulundu) {
                gunlukKayitlar[bugun].push_back({ ot.uygulamaAdi, gecenSaniye });
            }
        }
        aktifOturumlar.clear();
        verileriKaydet();
    }
};

int main() {
    #ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    #endif
    setlocale(LC_ALL, ".UTF8");

    EkranSuresiYoneticisi sistem;
    sistem.verileriYukle(); 
    int secim;

    while (true) {
        cout << "\n*** AKILLI DİJİTAL DENGE VE EKRAN TAKİP SİSTEMİ ***\n";
        cout << "1. Yeni Uygulama/Sekme Başlat (Arka Planda Çalışır)\n";
        cout << "2. Aktif Çalışan Uygulamaları Yönet / Kapat\n";
        cout << "3. Bugünün Günlük Raporunu Al\n";
        cout << "4. Haftalık Durum Raporu Al\n";
        cout << "5. Aylık Genel Rapor Al\n";
        cout << "6. Pasta Grafiği Aç\n";
        cout << "7. Sistemden Güvenli Çıkış\n";
        cout << "Seçiminiz: ";
        cin >> secim;

        if (cin.fail()) {
            cout << "Hatalı girdi! Lütfen sadece sayı giriniz.\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        if (secim == 1) {
            sistem.populerUygulamalariListele();
            int appSecim;
            cout << "Hangi uygulamayı/sekmeyi açacaksınız?: ";
            cin >> appSecim;
            
            if (cin.fail()) {
                cout << "Hatalı seçim yaptınız! Menüye yönlendiriliyorsunuz.\n";
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }
            sistem.uygulamaOturumuBaslat(appSecim);
        }
        else if (secim == 2) {
            sistem.aktifOturumlariYonet();
        }
        else if (secim == 3) {
            sistem.gunlukRapor();
        }
        else if (secim == 4) {
            sistem.haftalikRapor();
        }
        else if (secim == 5) {
            sistem.aylikRapor();
        }
        else if (secim == 6) {
            sistem.pastaGrafikRaporu();
        }
        else if (secim == 7) {
            sistem.acikOturumlariOtomatikKapat();
            cout << "Uygulama başarıyla kapatıldı. Tüm verileriniz saniyesine kadar kaydedildi. Sağlıklı günler dileriz!\n";
            break;
        }
        else {
            cout << "Geçersiz menü seçimi! Lütfen 1-7 arasında bir değer girin.\n";
        }
    }

    return 0;
}
