# Trafik Kasabası

**Araç yoğunluğuna göre uyarlamalı trafik ışığı kontrolü sunan izometrik 3B trafik simülasyonu.**  
Fırat Üniversitesi Bilgisayar Mühendisliği Tasarım Dersi — **33. Ekip**.

![Trafik Kasabası Simülasyon Genel Görünümü](docs/images/simulation-overview.png)

## Proje Özeti

**Trafik Kasabası**, [GlistEngine](https://github.com/GlistEngine/GlistEngine) ile C++17 kullanılarak geliştirilmiş izometrik 3B bir trafik simülasyonudur. Kullanıcı ızgara üzerinde yol, kavşak, tek yönlü şerit, trafik ışığı ve yaya geçidi düzenleyebilir; araçlar başlangıç noktalarından hedeflerine **IDM** araç takip modeliyle ilerlerken ışıkları dört farklı kontrolcüden biri yönetir:

- **Sabit zamanlı (`FixedTimeController`)**: Her fazda sabit **20 sn** yeşil (referans çizgisi).
- **Webster (`WebsterController`)**: Ölçülen akış oranlarından **60 sn**'de bir optimal çevrim ve faz sürelerini `C = (1.5L + 5) / (1 − Y)` formülüyle hesaplar (`[30, 120] sn` çevrim, `[5, 60] sn` yeşil).
- **Q-Learning (`QLearningController`)**: Kuyruk, bekleme ve komşu kavşak bilgisini `QTable` üzerinde kullanarak her saniye *fazı koru (0)* veya *sonraki faza geç (1)* kararını öğrenir (`assets/files/qtable.json`).
- **DQN (`DqnController`)**: Q tablosu yerine **12 → 16 → 2** boyutunda küçük bir sinir ağı ve hedef ağ kullanır (`assets/files/dqn.json`).

## Öne Çıkan Özellikler

- **Motordan bağımsız simülasyon çekirdeği:** Yol ağı, trafik fiziği, kontrolcüler, eğitim ve istatistik sınıfları GlistEngine olmadan derlenip test edilebilir (`tests/build_tests.sh`).
- **Deterministik güvenlik katmanı (`filterRequest`):** En az yeşil **5 sn**, en çok yeşil **60 sn**, sarı **3 sn**, tüm kırmızı **1 sn** kuralları ve çıkış alanı (spillback) kontrolü her kontrolcü için zorunludur; çakışan yeşil engellenir.
- **Yol ağı editörü:** Yol/ışık/tek yön/uç nokta/silme/ölçek araçları, arka plan haritası saydamlık ayarı, sürekli ağ doğrulama ve hazır demo haritaları (tek kavşak, koridor, 3×3 ızgara, kasaba, T kavşağı ve yaya geçitleri).
- **Canlı izleme & oynatma kontrolü:** Geri sarma (10 sn), duraklatma, tek adım, `0.25x–32x` hız, ısı haritası (`M`), her kavşak için canlı yeşil/süre/kuyruk tablosu.
- **Deneysel karşılaştırma & eğitim:** Aynı harita ve tohumlarla çizimsiz toplu koşu, %95 güven aralığı, eşleştirilmiş t-testi, çok iş parçacıklı Q-learning eğitimi.
- **Kayıt ve çoklu dil:** SQLite geçmiş kayıtları (`history.db`), CSV dışa aktarma, Türkçe / İngilizce dil desteği (`localization.db`) ve etkileşimli tanıtım/rehber.

## Uyarlamalı Sinyal Mantığı ve Deney Sonuçları

![Uyarlamalı Trafik Işığı Süreleri ve Faz Mantığı](docs/images/adaptive-signals.png)

> **Not:** `assets/files/demand_profiles.json` içindeki talep profilleri ekip tarafından üretilmiş **varsayımsal** değerlerdir; gerçek trafik sayımlarına dayanmaz. Grafikteki ortalama bekleme süreleri `docs/hafta9_rapor/results.csv` dosyasındaki **30 tohumlu** gerçek deney koşularından alınmıştır.

### Ekran Görüntüleri

| Isı Haritası Modu (`M`) | Uygulama İçi Karşılaştırma Modu (`K`) |
| :---: | :---: |
| ![Canlı Isı Haritası Modu](docs/images/simulation-heatmap.png) | ![Karşılaştırma Modu](docs/images/simulation-comparison.png) |

## Mimari

![Trafik Kasabası Sistem Mimarisi](docs/images/architecture.png)

- **Katmanlı ayrım:** Simülasyon, kontrolcü ve eğitim sınıfları GlistEngine'den bağımsızdır. `SceneRenderer`, `IsoCamera` ve Canvas ekranları `SimState` verisini yalnızca okur.
- **Strateji deseni:** Tüm kontrolcüler `TrafficController::decide(const SignalObservation&)` arayüzünü uygular; simülasyon hangi kontrolcünün seçili olduğunu bilmez.
- **Ekran başına bir canvas:** `src/` altında her ekran `XxxCanvas : gBaseCanvas` olarak ayrılır ve geçişler `appmanager->setCurrentCanvas(new XxxCanvas(root))` ile yapılır.

## Klasör Yapısı

```text
Trafik_kasabasi/
├── CMakeLists.txt           # GlistEngine CMake yapılandırması (C++17, gipJson eklentisi)
├── LICENSE                  # Apache 2.0 lisansı
├── LICENSES.md              # Üçüncü taraf varlık ve kütüphane lisansları
├── _macos/                  # macOS / iOS bundle yapılandırması ve Xcode yardımcıları
├── assets/
│   ├── databases/           # localization.sql/.db (TR/EN), history.db (SQLite)
│   ├── files/               # demand_profiles.json, scenarios.json, qtable.json, dqn.json, roadmap.json
│   ├── fonts/               # GNU FreeSans yazı tipleri
│   ├── images/              # Uygulama ikonları ve örnek harita
│   └── models/              # Kenney City Kit (yol/ışık) ve Car Kit (8 araç) .obj/.mtl modelleri
├── docs/
│   └── images/              # README görselleri ve optimize edilmiş ekran görüntüleri
├── src/                     # Düz yapıda tüm C++ kaynak ve başlık dosyaları (34 .cpp / 34 .h)
└── tests/
    ├── build_tests.sh       # GlistEngine gerektirmeyen test ve deney betiği
    ├── simtests.cpp         # Birim ve kabul testleri
    └── experiments.cpp      # Q-learning/DQN eğitimi ve karşılaştırma deneyleri
```

| Katman | Başlıca Sınıflar (`src/`) | GlistEngine Bağımlılığı |
| :--- | :--- | :---: |
| Uygulama | `gApp` | Var |
| Ekranlar & UI | `LanguageCanvas`, `IntroCanvas`, `MenuCanvas`, `NewSimCanvas`, `EditorCanvas`, `SimulationCanvas`, `CompareCanvas`, `TrainCanvas`, `HistoryCanvas`, `Hud`, `EscMenu`, `Button`, `Tutorial`, `ScreenEffects` | Var |
| 3B Çizim | `IsoCamera`, `SceneRenderer` | Var |
| Veri | `HistoryManager` (SQLite), `CsvWriter` | Yalnızca `HistoryManager` |
| Simülasyon | `RoadNetwork`, `TrafficScenario`, `TrafficSimulation`, `DemandProfile`, `RandomGenerator` | Yok |
| Kontrolcüler | `TrafficController`, `FixedTimeController`, `WebsterController`, `QTable`, `QLearningController`, `DqnController` | Yok |
| Eğitim & Deney | `ScenarioSet`, `TrainingManager`, `ComparisonManager`, `Statistics` | Yok |

## CMake ile Derleme ve Çalıştırma

### Ön Koşullar

- C++17 destekli derleyici (`clang++` veya `g++`) ve **CMake ≥ 3.10.2**
- **GlistEngine** deposu projenin iki üst dizininde (`../../GlistEngine`) ve **gipJson** eklentisi `../../glistplugins/gipJson` konumunda olmalıdır.
- Linux için `glfw`, `assimp`, `glew` ve `glm` paketleri kurulu olmalıdır.

### Linux / macOS (CMake)

```sh
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j
ln -sfn ../assets assets   # Uygulama varlıkları çalıştırılabilir dosyanın yanında arar
./GlistApp
```

> Ninja kullanmak isterseniz yapılandırma adımına `-G Ninja` ekleyip `ninja` ile derleyebilirsiniz.  
> Windows ortamında GlistEngine Eclipse üzerinden projeyi açıp *Release* yapılandırmasıyla derleyebilirsiniz.

### Birim Testleri ve Deneyler (GlistEngine Gerekmez)

Yalnızca C++17 derleyicisi (`clang++`), `glm` ve `gipJson` başlık dosyaları yeterlidir:

```sh
sh tests/build_tests.sh              # Birim ve kabul testlerini çalıştırır
sh tests/build_tests.sh experiments  # Model eğitimi + 30 tekrarlı deney -> tests/_build/results.csv
```

## Kullanım ve Kısayollar

### Editör

| Tuş / Fare | İşlev |
| :--- | :--- |
| `1–6` | Araç seçimi: yol, ışık, tek yön, uç nokta, sil, ölçek |
| `C` | Kontrolcü değiştir (Sabit → Webster → Q-learning → DQN) |
| `B` / `N` / `O` | Harita arka planı yükle / kaldır / saydamlık (%20 adım) |
| `V` / `L` / `X` | Haritayı kaydet / yükle / temizle |
| `Enter` / `K` | Simülasyonu başlat / karşılaştırma modunu aç |
| `W A S D`, `Q / E`, tekerlek | Kamera kaydır, döndür ve yakınlaştır |
| `H` / `Esc` | Yardım / ana menü |

### Simülasyon

| Tuş | İşlev |
| :--- | :--- |
| `Boşluk` | Duraklat / devam et |
| `T` / `Sağ ok` | Tek adım ilerle |
| `R` / `Sol ok` | 10 sn geri sar |
| `Z` / `X` (veya `Aşağı` / `Yukarı`) | Hız ayarla (`0.25x–32x`) |
| `F` / `End` | Sona atla |
| `M` | Isı haritasını aç / kapat |
| `V` / `K` | Sonuçları CSV olarak kaydet / karşılaştırma modu |
| `H` / `Esc` | Yardım / menü |

## Lisans ve Katkı

- **Uygulama kodu:** [Apache License 2.0](LICENSE)
- **Üçüncü taraf varlıklar:** Detaylı kaynak ve lisans listesi [LICENSES.md](LICENSES.md) dosyasındadır.
  - [Kenney City Kit (Roads)](https://kenney.nl/assets/city-kit-roads) & [Kenney Car Kit](https://kenney.nl/assets/car-kit) — CC0 1.0
  - [GNU FreeFont (FreeSans)](https://www.gnu.org/software/freefont/) — GPLv3 + font gömme istisnası
  - [GlistEngine](https://github.com/GlistEngine/GlistEngine) — Apache 2.0 · [glm](https://github.com/g-truc/glm) — MIT

### Ekip

| Üye | Sorumluluk Alanı |
| :--- | :--- |
| **Hasan Cem Eren** | Simülasyon çekirdeği, yol ağı, 3B sahne çizimi |
| **Abdulkadir Uşakli** | Kontrolcüler (Sabit, Webster, Q-learning, DQN) ve eğitim |
| **Semih Arda Pirlioğlu** | Arayüz ekranları, yerelleştirme ve veri yönetimi |

Katkı sağlamak için yeni özellik veya hata düzeltmelerinizi açıklayıcı bir commit mesajı ve pull request ile gönderebilirsiniz. Çekirdek (`src/`) değişikliklerinde `sh tests/build_tests.sh` çıktısının başarılı olduğundan emin olun.
