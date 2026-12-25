# Kim ne iş yaptı? – 33. Ekip görev ve dosya dağılımı

Proje: Simülasyonda araç yoğunluğuna göre trafik ışığı sürelerinin ayarlanması (GlistEngine, C++).
Dağılım, haftalık raporlardaki rollere göre yazılmıştır.

| Üye | Rol (raporlardaki) | İş paketleri |
|---|---|---|
| Hasan Cem Eren (230260078) | Simülasyon Tasarımcısı / Geliştiricisi | İP 2, İP 3 (sahne canlandırma), İP 6 |
| Abdulkadir Uşakli (230260079) | Kontrolcü ve Eğitim Geliştiricisi / Test Sorumlusu | İP 4, İP 6, İP 7 (sonuç belgesi) |
| Semih Arda Pirlioğlu (240260172) | Arayüz ve Veri Katmanı Geliştiricisi | İP 1 (modeller), İP 3 (editör), İP 5, İP 7 (sunum) |

Kaptanlar: 6. hafta Hasan, 7. hafta Abdulkadir, 8. hafta Semih, 9. hafta Hasan.

## 1. Hasan Cem Eren – simülasyon çekirdeği ve sahne

| Görev | İş | Dosyalar |
|---|---|---|
| S1 | Izgara ve dünya veri modeli | `src/RoadNetwork.*` |
| S2 | Sabit adımlı simülasyon döngüsü, tohumlu RNG | `src/TrafficSimulation.*`, `src/RandomGenerator.h` |
| S3 | Yol ağı grafiği, rota, erişilebilirlik denetimi | `src/RoadNetwork.*` |
| S4 | Araç modeli (IDM araç takibi) | `src/TrafficSimulation.*`, `src/TrafficScenario.*` |
| S5 | Sinyal modeli (faz, sarı, tam kırmızı) | `src/TrafficSimulation.*` |
| S6 | Güvenlik katmanı (çakışan yeşil, çarpışma sayaçları) | `src/TrafficSimulation.*` |
| S7 | Tıkanma ve zaman aşımı | `src/TrafficSimulation.*` |
| S8 | Anlık görüntü ve geri sarma | `src/TrafficSimulation.*` |
| S9 | T kavşağı ve yaya geçidi ışığı | `src/TrafficSimulation.*`, `src/RoadNetwork.*` |
| S10 | Çizimsiz hızlı koşu | `src/TrafficSimulation.*` |
| E5 | Araç ve ışıkların canlandırılması | `src/SceneRenderer.*` |
| D1 | Karşılaştırma modu | `src/ComparisonManager.*`, `src/CompareCanvas.*` |
| D4 (ortak) | Demo haritaları | `src/RoadNetwork.*` |
| O2 | Isı haritası | `src/SceneRenderer.*`, `src/TrafficSimulation.*` |

Ortak dosyalar (kaptan/entegrasyon): `src/main.cpp`, `src/gApp.*`, `CMakeLists.txt`, `tests/simtests.cpp`, `tests/build_tests.sh`, `docs/haftaN_rapor/`, `GEMINI*.md`, `.gitignore`, `LICENSE`.

## 2. Abdulkadir Uşakli – kontrolcü, eğitim ve deneyler

| Görev | İş | Dosyalar |
|---|---|---|
| C1 | Sanal saat ve talep profilleri | `src/DemandProfile.*`, `assets/files/demand_profiles.json` |
| C2 | Q tablosu ve güncelleme kuralı | `src/QTable.*` |
| C3 | Kontrolcü arayüzü ve sabit zamanlı kontrolcü | `src/TrafficController.*`, `src/FixedTimeController.*` |
| C4 | Metrikler | `src/TrafficSimulation.*` (sonuç sayaçları), `src/Statistics.*` |
| C5 | Webster kontrolcüsü | `src/WebsterController.*` |
| C6 | Durum kodlayıcı ve ödül | `src/QLearningController.*` |
| C7 | Q-learning kontrolcüsü, model kaydet/yükle | `src/QLearningController.*`, `assets/files/qtable.json` |
| C8 | Komşu kavşak bilgisi | `src/QLearningController.*` |
| C9 | Eğitim ve test senaryo kümeleri | `src/ScenarioSet.*`, `assets/files/scenarios.json` |
| C10 | Çok iş parçacıklı eğitim | `src/TrainingManager.*` |
| D2 | Karşılaştırmalı deney ve istatistik | `src/Statistics.*`, `tests/experiments.cpp` |
| D3 | Çok kavşaklı deney | `tests/experiments.cpp` |
| D5 | Sonuç belgesi | `docs/sonuc_belgesi/` |
| O3 | Derin Q-ağı (DQN) | `src/DqnController.*`, `assets/files/dqn.json` |

## 3. Semih Arda Pirlioğlu – arayüz ve veri katmanı

| Görev | İş | Dosyalar |
|---|---|---|
| A1 | Proje kurulumu, klasör yapısı | `CMakeLists.txt` (ortak), klasör düzeni |
| A2 | 3B modeller ve lisans | `assets/models/`, `LICENSES.md` |
| E1 | İzometrik kamera ve ızgara çizimi | `src/IsoCamera.*` |
| E2, E3, E4 | Yol/kavşak/ışık yerleştirme, ışık kuralları, tek yön, uç noktalar | `src/EditorCanvas.*` |
| E6 | Yol ağı doğrulama arayüzü | `src/EditorCanvas.*` |
| U3 | Ana menü, yeni simülasyon ekranı | `src/MenuCanvas.*`, `src/NewSimCanvas.*` |
| U4 | Esc menüsü | `src/EscMenu.*` |
| U1 | Oynatma kontrolleri ve sanal saat | `src/SimulationCanvas.*`, `src/Hud.*` |
| U2 | Sonuç paneli ve Train ekranı | `src/TrainCanvas.*`, `src/SimulationCanvas.*` |
| U5 | SQLite ile geçmiş kayıtlar | `src/HistoryManager.*`, `src/HistoryCanvas.*` |
| O1 | CSV dışa aktarma | `src/CsvWriter.*` |
| U6 | Harita arka planı ve ölçek aracı | `src/EditorCanvas.*` |
| D4 (ortak) | Demo haritaları menüsü | `src/MenuCanvas.*` |
| D6 | Sunum slaytları ve README | `docs/sunum/`, `README.md` |

## 4. Haftalara göre (raporlara göre)

| Hafta | Hasan | Abdulkadir | Semih |
|---|---|---|---|
| 1–5 | S1–S10, E5, D1 (ilk sürüm) | C1–C10 (ilk sürüm) | A1, A2, E1–E6, U1–U5 (ilk sürüm) |
| 6 (kaptan Hasan) | Kod düzeni yenilemesi, S8, D4 | C9, D2 | Ekran sınıflarına bölme, U1, D4 menüsü |
| 7 (kaptan Abdulkadir) | D1 | C8, C10 | U2, U5, O1 |
| 8 (kaptan Semih) | S9, O2 | D3, D5, O3 | U6, D6 |
| 9 (kaptan Hasan) | Final sunumu, entegrasyon | Final sunumu, deneyler | Final sunumu, README |

## 5. GitHub'a yükleme

Her üye kendi işini **kendi GitHub hesabıyla**, kendi dosyalarını commit'leyerek yükler. Geçmiş sahte tarih veya yazarla yeniden yazılmaz; commit'ler gerçek tarihiyle atılır.

**Hasan (depo sahibi):**
1. GitHub'da depoyu açar, Semih ve Abdulkadir'i ortak çalışan (Settings → Collaborators) olarak ekler.
2. Ortak dosyaları `main` dalına yükler (`main.cpp`, `gApp.*`, `CMakeLists.txt`, `tests/simtests.cpp`, `tests/build_tests.sh`, `docs/haftaN_rapor/`, `.gitignore`, `LICENSE`). Sonra `git remote add origin <adres>` ve `git push -u origin main`.
3. Aşağıdaki komutla herkesin paketini hazırlar ve gönderir:

```sh
sh docs/uye_paketi.sh abdulkadir
sh docs/uye_paketi.sh semih
```

**Her üye (kendi bilgisayarında):**

```sh
git clone <depo-adresi> && cd <depo>
git config user.name "Ad Soyad"
git config user.email "github-e-postan"
unzip -o ~/Downloads/<uye>.zip          # paketi depo üzerine aç
sh docs/katki_yukle.sh <uye>            # her görev grubu için ayrı dal + commit
git push -u origin --all                # dalları gönder
```

Sonra GitHub'da her dal için Pull Request açılır ve `main`'e birleştirilir. Hasan kendi dalları için aynı komutları (`sh docs/katki_yukle.sh hasan`) kullanır.

**Kural:** Herkes kendi bölümündeki kodu açıp okuyabilmeli, projeyi kendi bilgisayarında derleyip çalıştırabilmeli ve sunumda kendi bölümünü anlatabilmelidir.
