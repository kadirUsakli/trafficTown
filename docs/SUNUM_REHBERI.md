# Sunum Rehberi (≈10 dk)

## Önce hazırlık
- `cd _build/linux && ./GlistApp` ile uygulamayı önceden aç, çalıştığını gör.
- Yedek: `docs/sunum/sunum.pdf` (11 slayt) ve `docs/sunum/ekran_*.png`.

## En kolay yol: rehberle sun
Ana menüden **Nasıl kullanılır? (Rehber)**: 19 adımda (~3 dk) yaptırarak sorunu, çözümü, dört kontrolcüyü, editörü, ışık süreleri panelini, sonuçları, karşılaştırmayı ve bulguları anlatır. `Boşluk` ileri, `Backspace` geri; görev adımları ilgili tuşa basınca geçer. Demo haritası olarak **3 x 3 ızgara** seç.

## Akış

| # | Ne göster | Tek cümle |
|---|---|---|
| 1 | Slayt 1–2 | Sabit ışıklar yoğunluğa uyum sağlayamaz; biz öğrenen bir kontrolcü yaptık. |
| 2 | **Canlı:** Menü → Demo haritaları → **3×3 ızgara** → Enter | İzometrik 3B simülasyon; araçlar ışıklara göre ilerliyor. |
| 2b | Simülasyonda sol üstteki **Işık süreleri** paneli | Yoğun yöne daha uzun yeşil veriliyor: projenin asıl amacı burada görünüyor. |
| 3 | Simülasyonda `Yukarı` (hız), `Sol ok` (geri sar), `M` (ısı haritası) | Aynı tohum aynı sonucu verir, bu yüzden geri sarma birebir. |
| 4 | Demo haritaları → **T kavşağı ve yaya geçitleri** | Yayalar bekleyip karşıya geçiyor, geçitte araç kalmıyor. |
| 5 | Editörde bir yol çiz, ışık koy, `C` ile kontrolcü değiştir | Kullanıcı kendi haritasını çizebiliyor; hatalı harita kırmızı işaretlenip başlamıyor. |
| 6 | **Canlı:** `K` → Karşılaştırma modu | Sabit, Webster, Q-learning aynı harita ve tohumlarda yarışıyor; t-testi ve güven aralığı var. |
| 7 | **Train** ekranı (sadece aç, ilerleme/öğrenme eğrisini göster) | Eğitim arka planda paralel iş parçacıklarıyla çalışıyor. |
| 8 | Slayt: sonuç grafikleri (`bekleme.png`, `dqn.png`) | 3×3 ızgarada Q-learning sabite göre %44, Webster'a göre %17 daha az bekletiyor. |
| 9 | Slayt: sınırlamalar | Tek kavşakta Webster daha iyi; DQN sadece ızgarada başarılı; talepler varsayımsal. |
| 10 | Geçmiş simülasyonlar ekranı (varsa süre) | Biten her koşu SQLite'a yazılıyor, tıklayınca aynı tohumla yeniden oynuyor. |

## Mutlaka vurgula
- **Çarpışma 0, çakışan yeşil 0** (güvenlik katmanı her isteği denetliyor).
- **80 otomatik test** geçiyor; simülasyon çekirdeği motordan bağımsız.
- Kasaba haritası eğitimde hiç kullanılmadı, Q-learning yine de Webster düzeyinde çıktı (genelleme).

## Sorulabilecek sorular
- *Neden tek kavşakta Q-learning kötü?* Faz değiştirme maliyeti tek kavşağa yaramıyor, tek ayar her haritada en iyi değil; bunu sınırlama olarak yazdık.
- *Sayılar gerçek mi?* Hepsi 30 tekrarlı gerçek koşulardan (`docs/hafta9_rapor/results.csv`); talep profilleri varsayımsal, yani sonuçlar göreli.
- *DQN neden zayıf?* Ayrıca ayar yapmadık; sadece ızgarada en iyi (14,9 sn).

## Sunum günü riskleri
- Canlı demo takılırsa slayttaki ekran görüntülerine geç.
- Karşılaştırma ve Train ekranlarını önceden bir kez aç, ilk açılışı sahnede bekleme.
- Konuşmacı dağılımı: simülasyon/güvenlik (Hasan), kontrolcü/sonuç (Abdulkadir), arayüz/veri (Semih).
