# Üçüncü taraf varlıklar ve lisanslar

| Varlık | Klasör | Kaynak | Lisans |
|---|---|---|---|
| Kenney City Kit (Roads) – yol parçaları (düz, viraj, T kavşağı, dört yollu kavşak, ışıklı kavşak), trafik ışığı | `assets/models/kenny_city` | https://kenney.nl/assets/city-kit-roads | CC0 1.0 (kamu malı) |
| Kenney Car Kit – sedan, taksi, SUV, van, hatchback, polis, kamyon, kurye aracı | `assets/models/kenney_car_kit` | https://kenney.nl/assets/car-kit | CC0 1.0 (kamu malı) |
| GNU FreeFont (FreeSans) | `assets/fonts/FreeSans*.ttf` | https://www.gnu.org/software/freefont/ | GPLv3 + yazı tipi gömme istisnası |
| GlistEngine | `../../GlistEngine` | https://github.com/GlistEngine/GlistEngine | Apache 2.0 |
| glm | araç zinciri (`zbin/.../include/glm`) | https://github.com/g-truc/glm | MIT |

Notlar:

- Kenney paketleri CC0 olduğu için atıf zorunlu değildir; yine de kaynak olarak listelenir.
- Modeller GlistEngine `gModel` ile `.obj/.mtl` olarak doğrudan yüklenir; dönüştürme gerekmedi. Kullanılan parçalar: `road-straight`, `road-bend`, `road-intersection`, `road-crossroad`, `road-intersection-path`, `road-crossroad-path`, `road-end-round`, `road-square`, `traffic-light` ve sekiz araç modeli.
- `assets/files/demand_profiles.json` içindeki talep profilleri ekip tarafından üretilmiş **varsayımsal** değerlerdir; gerçek trafik sayımına dayanmaz.
- Uygulama kodu deponun kök `LICENSE` dosyasındaki Apache 2.0 lisansı altındadır.
